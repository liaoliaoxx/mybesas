#!/usr/bin/env python
# -*- coding:gbk -*-
import os
import sys
import time
import json
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist
from lib.commonlib.imubconf import *

class FeedAsXboxStubData(object):
    mapper_name_list = []

    def __init__(self):
        self.mapper_name_list = ["status","result_status","result"]

        # shantou-adrest
        self.shantou_adrest_base = {"status": "1", "result_status": "1",
                "result": { "content":"{}", "field_metas":"{}", "image_metas":"{}" }}
        self.mapper_shantou_adrest_list = {'status': '0', 'mapper_result': []}
        self.mapper_shantou_adrest_list['mapper_result'].append(self.shantou_adrest_base)

        # shantou-adrest-new
        self.shantou_adrest_new_base = {"status": "1", "result_status": "1",
                "result": { "content":"{}", "field_metas":"{}", "image_metas":"{}" }}
        self.mapper_shantou_adrest_new_list = {'status': '0', 'mapper_result': []}
        self.mapper_shantou_adrest_new_list['mapper_result'].append(self.shantou_adrest_new_base)

        # store-adrest
        self.store_adrest_base = {"status": "1", "result_status": "1",
                "result": { "content":"{}", "field_metas":"{}", "image_metas":"{}" }}
        self.mapper_store_adrest_list = {'status': '0', 'mapper_result': []}
        self.mapper_store_adrest_list['mapper_result'].append(self.store_adrest_base)

        # intent-model-cuid
        self.intent_model_base = {"status": "1", "result_status": "1", "result": {"items":[{"intent":"intent-query-cuid"}]}}
        self.mapper_intent_model_list = {'status': '0', 'mapper_result': []}
        self.mapper_intent_model_list['mapper_result'].append(self.intent_model_base)

        # intent-model-passport
        self.intent_model_passport_base = {"status": "1", "result_status": "1", "result": {"query": ["intent-model-passport"]}}
        self.mapper_intent_model_passport_list = {'status': '0', 'mapper_result': []}
        self.mapper_intent_model_passport_list['mapper_result'].append(self.intent_model_passport_base)

        #pvr-dict-545
        self.pvr_dict_545_base = {"status": "1", "result_status": "1", "result": {"cpm": 1.0, "trade": 3, "post_epvq": 0.1}}
        self.mapper_pvr_dict_545_list = {'status': '0', 'mapper_result': []}
        self.mapper_pvr_dict_545_list['mapper_result'].append(self.pvr_dict_545_base)


        # query-package
        self.query_package_base = {"status": "1", "result_status": "1",
                "result": {"query": ["query-package"]}}
        self.deep_intentq_user_base = {"status": "1", "result_status": "1",
                "result": {"weights": []}}
        self.deep_intentq_query_base = {"status": "1", "result_status": "1",
                "result": {"weights": []}}
        self.mapper_query_package_list = {'status': '0', 'mapper_result': []}
        self.mapper_query_package_list['mapper_result'].append(self.query_package_base)

        self.mapper_deep_intentq_user_list= {'status': '0', 'mapper_result': []}
        self.mapper_deep_intentq_user_list['mapper_result'].append(self.deep_intentq_user_base)

        self.mapper_deep_intentq_query_list= {'status': '0', 'mapper_result': []}
        self.mapper_deep_intentq_query_list['mapper_result'].append(self.deep_intentq_query_base)

        # otpa-package
        self.otpa_package_base = {"status": "1", "result_status": "1",
                "result": {"pkg_items": [{"id": 123, "weight": 0.5, "source": 2}]}}
        self.mapper_otpa_package_list = {'status': '0', 'mapper_result': []}
        self.mapper_otpa_package_list['mapper_result'].append(self.otpa_package_base)

        # audience_retarget
        self.audience_retarget_package_base = {"status": "1", "result_status": "1",
                "result": {"pkg_items": [{"id": 123, "source_weight": 2}]}}
        self.mapper_audience_retarget_package_list = {'status': '0', 'mapper_result': []}
        self.mapper_audience_retarget_package_list['mapper_result'].append(self.audience_retarget_package_base)

        # feedbes_xbox
        self.feedbes_xbox_base = {"status": "1", "result_status": "1",
                "result": {"profile":["total^C16-0^Aideaid^C1234:10-0^B4567:6-0"]}}
        self.mapper_feedbes_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_feedbes_xbox_list['mapper_result'].append(self.feedbes_xbox_base)

        #applist_from_sdklog
        self.BesSdkApplist = {"status": "0", "result_status": "0", "result": {"applist": [11111, 22222, 33333]}}
        self.mapper_BesSdkApplist_list = {"status": "0", "mapper_result": []}
        self.mapper_BesSdkApplist_list["mapper_result"].append(self.BesSdkApplist)

        #bes_query_profile_xbox_3day
        self.BesQueryProfile3day = {"status": "0", "result_status": "0", "result": {"timespan":7, "search": \
        [{"query": "11", "weight": 1.0}], "feed": [{"query": "11", "weight": 1.0}], \
        "click": [{"query": "11", "weight": 1.0}]}}
        self.mapper_BesQueryProfile3day_list = {"status": "0", "mapper_result": []}
        self.mapper_BesQueryProfile3day_list["mapper_result"].append(self.BesQueryProfile3day)

        #bes_query_profile_xbox_7day
        self.BesQueryProfile7day = {"status": "0", "result_status": "0", "result": {"timespan":7, "search": \
        [{"query": "11", "weight": 1.0}], "feed": [{"query": "11", "weight": 1.0}], \
        "click": [{"query": "11", "weight": 1.0}]}}
        self.mapper_BesQueryProfile7day_list = {"status": "0", "mapper_result": []}
        self.mapper_BesQueryProfile7day_list["mapper_result"].append(self.BesQueryProfile7day)

        #bes_query_profile_xbox_15day
        self.BesQueryProfile15day = {"status": "0", "result_status": "0", "result": {"timespan":7, "search": \
        [{"query": "11", "weight": 1.0}], "feed": [{"query": "11", "weight": 1.0}], \
        "click": [{"query": "11", "weight": 1.0}]}}
        self.mapper_BesQueryProfile15day_list = {"status": "0", "mapper_result": []}
        self.mapper_BesQueryProfile15day_list["mapper_result"].append(self.BesQueryProfile15day)

        #bes_query_profile_xbox_30day
        self.BesQueryProfile30day = {"status": "0", "result_status": "0", "result": {"timespan":7, "search": \
        [{"query": "11", "weight": 1.0}], "feed": [{"query": "11", "weight": 1.0}], \
        "click": [{"query": "11", "weight": 1.0}]}}
        self.mapper_BesQueryProfile30day_list = {"status": "0", "mapper_result": []}
        self.mapper_BesQueryProfile30day_list["mapper_result"].append(self.BesQueryProfile30day)

        #cuid_post_ctr_group_table_name
        self.CuidPostCtrGroup = {"status": "1", "result_status": "1", "result": {"cuid_group_id": 2}}
        self.mapper_CuidPostCtrGroup_list = {"status": "0", "mapper_result": []}
        self.mapper_CuidPostCtrGroup_list["mapper_result"].append(self.CuidPostCtrGroup)

        #tieba cuid ignore ad
        self.TiebaCuidIgnoreAds  = {"status": "0", "result_status": "0", "result": {"tag": 1}}
        self.mapper_TiebaCuidIgnoreAds_list = {"status": "0", "mapper_result": []}
        self.mapper_TiebaCuidIgnoreAds_list["mapper_result"].append(self.TiebaCuidIgnoreAds)

        #novel dynamic interval
        self.NovelDynamicInterval  = {"status": "0", "result_status": "0", "result": {"interval": ["6"]}}
        self.mapper_NovelDynamicInterval_list = {"status": "0", "mapper_result": []}
        self.mapper_NovelDynamicInterval_list["mapper_result"].append(self.NovelDynamicInterval)

        #tieba brand weight
        self.TiebaBrandWeight  = {"status": "0", "result_status": "0", "result": {"brand_info": \
                [{"sign": 123456, "weight": 1.0}]}}
        self.mapper_TiebaBrandWeight_list = {"status": "0", "mapper_result": []}
        self.mapper_TiebaBrandWeight_list["mapper_result"].append(self.TiebaBrandWeight)

        # video-feature
        self.video_feature_base = {"status": "1", "result_status": "1",
                "result": {"occasions": [{"position_x": 10, "position_y": 10, "start_time": 10,
                    "duration": 5, "type": 1},
                    {"position_x": 10, "position_y": 10, "start_time": 6, \
                            "duration": 3, "type": 1}],
                    "keywords": []}}
        self.mapper_video_feature_list = {'status': '0', 'mapper_result': []}
        self.mapper_video_feature_list['mapper_result'].append(self.video_feature_base)

        # video-ad-sem-vec
        self.video_ad_sem_vec_base = {"status":"1", "result_status":"1", \
                                    "result":{"sem_vecs": ["1.0 2.0 3.0", "2.0 3.0 4.0"]}}
        self.mapper_video_ad_sem_vec_list = {'status': '0', 'mapper_result': []}
        self.mapper_video_ad_sem_vec_list['mapper_result'].append(self.video_ad_sem_vec_base)

        # ideaid_material
        self.ideaid_material_base = {"status":"1", "result_status":"1", \
                "result":{"material":["images:image':'http://big.jpg"]}}
        self.mapper_ideaid_material_list = {'status': '0', 'mapper_result': []}
        self.mapper_ideaid_material_list['mapper_result'].append(self.ideaid_material_base)

        # xbox_positionq_info
        self.xbox_positionq_info_base = {"status":"1", "result_status":"1", \
                "result":{"user_info_content":"3_9"}}
        self.mapper_xbox_positionq_info_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_positionq_info_list['mapper_result'].append(self.xbox_positionq_info_base)

        #skip support cuid whitelist
        self.quit_support_cuid_whitelist_info_base = {"status":"1", "result_status":"1", \
                "result":{"trade1": [18, 19, 20]}}
        self.mapper_quit_support_cuid_whitelist_info_list = {'status': '0', 'mapper_result': []}
        self.mapper_quit_support_cuid_whitelist_info_list['mapper_result'].append( \
            self.quit_support_cuid_whitelist_info_base)

        # xbox query interst
        self.game_interest_query_dict_info_base = {"status":"1", "result_status":"1", \
                "result":{"query":"abcdefg", "num":1}}
        self.mapper_game_interest_query_dict_info_list = {'status': '0', 'mapper_result': []}
        self.mapper_game_interest_query_dict_info_list['mapper_result'].append(self.game_interest_query_dict_info_base)

        # xbox_novel_scene
        self.xbox_novel_scene_base = {"status": "0", "result_status": "0", \
                "result":{"gid": 4316811749, "penname": "xiaoshuo", "site": "xiaoshuo", \
                        "description": "xiaoshuo", "chaptercount": 1, "category": "xiaoshuo", \
                        "tagname": "xiaoshuo", "bookstatus": 1, "word_sum": 1, \
                        "price_status": 1, "book_type": 1, \
                        "bookemb": "0.763283|-0.362146|0.240098|1.18869|-0.089518|-0.0193807|-0.442962|-0.749518|0.19077|0.291868|0.373011|-0.751509|0.215729|-0.124521|0.291811|0.342805|-0.52999|-0.478435|0.501721|0.257172|0.0584958|-0.270859|-0.313911|0.250102|0.589913|-0.162108|-0.223818|0.0245992|-0.307605|-0.233242|0.650842|0.269059|0.664807|-0.42608|0.634473|0.673055|-0.360165|0.123059|-0.211457|0.0914573|0.421263|0.338812|0.507716|0.0827556|-0.840979|0.200777|-0.342116|-0.184479|0.112407|0.0297379|-0.36704|-0.111776|-0.109175|-0.584864|-0.349431|-0.154317|0.342781|-0.132325|-0.704323|0.121062|-0.381209|0.0886392|-0.798343|-0.400762|-0.0285814|-0.356256|-0.0482522|0.108038|-0.218095|-0.171311|-0.467335|-0.1611|-0.903318|0.690974|0.473126|0.468316|0.123433|-0.127941|-0.0936057|0.135648|-0.468734|0.316006|-0.0771798|0.671819|0.544947|0.279016|-0.605747|-0.340665|0.76692|-0.147287|-0.370068|-0.063079|0.181919|0.663365|-0.349539|0.453486|-0.440896|0.274596|-0.285299|0.101931|0.233843|0.31537|1.11246|-0.0704603|-0.120869|0.667789|0.405591|-0.325876|-0.532191|0.40368|0.00790739|0.312106|0.137331|0.0950455|0.127911|-0.334013|-0.256685|0.37422|0.184373|0.485138|0.66977|-0.323798|-0.659152|0.17359|0.110916|-0.0327722|-0.603342|-0.113171|-0.256221|1.29663|-0.128223|0.746986|0.669882|0.0198672|0.578895|0.734656|-0.0969771|0.109822|0.0943854|0.335551|-0.835645|0.241137|-0.366543|-0.384707|0.363197|-0.426572|0.33426|-0.38399|-0.236426|0.360048|-0.195576|0.144197|0.277533|-0.909191|-0.264301|0.144953|0.104695|0.355808|-0.514496|-0.571111|0.27186|0.417967|0.243897|-0.322193|1.13258|0.605498|-0.664508|0.796358|-0.494963|0.733083|0.332994|-0.507648|0.120533|1.39227|0.824375|-0.378432|-0.514552|-0.428926|0.217227|-0.12764|-0.659495|-0.806196|-0.149143|-0.629667|0.054386|-0.27168|0.205585|-0.203731|-0.312965|0.462518|-0.104041|-0.0587395|-0.528945|0.467394|0.444435|0.323769|-0.251102|0.484025|0.94519|-1.11781", \
                        "pretrain_emb1": "0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0|0.0", \
                        "pretrain_emb2": "-0.158816|-0.537463|-0.111795|0.0286408|-0.132473|-0.270865|-0.105982|0.0824141|0.470148|-0.399926|-0.786161|0.34986|-0.509633|0.315506|-0.395633|-0.0561046|-0.452007|0.432012|-0.391884|-0.360379|-0.329332|0.334968|0.614023|0.475811|0.388267|0.190752|-0.17813|0.345349|-0.252828|0.245475|0.143858|-0.00642652|0.0788754|0.474772|0.610699|0.345904|-0.38998|-0.120497|-0.0320113|-0.498373|-0.204041|-0.131896|-0.179219|-0.0428295|-0.220217|-0.27506|0.48422|-0.388859|0.0895733|-0.460434|-0.45844|-0.131871|-0.114865|-0.00595733|-0.200603|-0.0137866|0.122993|-0.264589|-0.549693|-0.205084|0.00943045|0.112221|0.179464|0.335677|0.132599|-0.0899034|-0.0748479|0.00407076|-0.244027|0.614167|-0.11158|0.0598546|0.632426|0.106691|-0.118407|-0.523333|-0.0588743|-0.133361|-0.497965|-0.055449|0.421698|-0.115566|-0.196583|0.0579814|-0.825131|-0.566569|-0.169664|0.0400034|-0.135383|0.0884759|0.168644|-0.0229879|0.47992|-0.279024|0.244816|-0.0558598|0.404286|0.336051|0.101006|-0.761689|0.116032|0.194334|-0.0445257|-0.521399|0.403086|0.175619|0.171132|0.643417|0.185959|-0.106787|-0.0384869|0.0992118|-0.148846|-0.145909|0.0949112|-0.265099|0.0858518|-0.162213|0.110753|0.369174|0.610795|0.0543013|0.0546591|0.641661|-0.278887|0.453431|0.630208|-0.0821367|-0.230889|-0.0803996|0.0334528|-0.571108|-0.132838|-0.0530232|0.433558|-0.100024|0.349198|0.0394898|0.199727|-0.67992|0.409954|-0.00414992|0.119752|0.287406|-0.235647|0.00121174|-0.396277|0.2251|-0.554989|-0.262909|-0.463495|-0.437518|0.305437|0.0957374|0.639455|0.205538|-0.0288971|0.205132|0.401228|-0.364631|-0.104771|0.545115|0.326802|-0.0653306|0.275085|0.266628|-0.115918|0.0147913|0.344211|0.27132|-0.477835|0.00212526|0.313801|0.362492|-0.0637204|0.0657908|-0.0440828|-0.325457|0.0888", \
                         "placeholder1": 7, "placeholder2": 8}}
        self.mapper_xbox_novel_scene_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_novel_scene_list['mapper_result'].append(self.xbox_novel_scene_base)

        # bes_user2attention
        self.xbox_bes_user2attention_base = {"status": "0", "result_status": "0", \
                "result":{"bes_refresh_state": "bes", "bes_refresh_count": "bes", \
                        "bes_category_profile": "bes", "bes_site_profile": "bes", "bes_feed_attention_video": "bes", \
                        "bes_feed_attention_short_attentions": "bes", "bes_realtime_total_status": "bes", \
                        "bes_realtime_ideaid_status": "bes", "bes_realtime_mtid_status": "bes"}}
        self.mapper_xbox_bes_user2attention_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_user2attention_list['mapper_result'].append(self.xbox_bes_user2attention_base)

        # bes_clk_conv_profile
        self.xbox_bes_clk_conv_profile_base = {"status": "0", "result_status": "0", \
                "result":{"bes_clk_conv_profile_day30": "bes", "bes_clk_conv_profile_day7": "bes"}}
        self.mapper_xbox_bes_clk_conv_profile_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_clk_conv_profile_list['mapper_result'].append(self.xbox_bes_clk_conv_profile_base)

        # bes_mtj_profile
        self.xbox_bes_mtj_profile_base = {"status": "0", "result_status": "0", \
                "result":{"bes_mtj_title_term_7day_profile": "test:1xbox:1"}}
        self.mapper_xbox_bes_mtj_profile_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_mtj_profile_list['mapper_result'].append(self.xbox_bes_mtj_profile_base)

        # bes_interested_term
        self.xbox_bes_interested_term_base = {"status": "0", "result_status": "0", \
                "result":{"game_query_profile": "-", "game_title_profile": "-", "gt_game_profile": "-", \
                "game_tag_profile": "-", "mtj_title_profile": "-", "entity_profile": "-", \
                "tieba_profile": "-", "game_attention": "-"}}
        self.mapper_xbox_bes_interested_term_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_interested_term_list['mapper_result'].append(self.xbox_bes_interested_term_base)

        # bes_trade_game_profile
        self.xbox_bes_trade_game_profile_base = {"status": "0", "result_status": "0", \
                "result":{"clks_pattern": "-", "main_interest_2day": "-", "general_interest_2day": "-", \
                "main_interest_7day": "-", "general_interest_7day": "-", "main_interest_14day": "-", \
                "general_interest_14day": "-", "main_interest_30day": "-", "general_interest_30day": "-"}}
        self.mapper_xbox_bes_trade_game_profile_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_trade_game_profile_list['mapper_result'].append(self.xbox_bes_trade_game_profile_base)
 
        # xbox_pc_window_trans
        self.xbox_pc_window_trans_base = {"status": "0", "result_status": "0", \
                "result":{"url": "www.baidu.com", "mtid": 16571}}
        self.mapper_xbox_pc_window_trans_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_pc_window_trans_list['mapper_result'].append(self.xbox_pc_window_trans_base)

        #BesMtTransformMaterial
        self.bes_mt_transform_material_base = {"status":"1", "result_status":"1", \
                "result":{"url":["http://big2.jpg"], "csid":["0"], "image_type":7, "mt_id":16515, "posterior_info":"0", "ext_info":"0"}}
        self.mapper_bes_mt_transform_material_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_mt_transform_material_list['mapper_result'].append(self.bes_mt_transform_material_base)
        
        #OpenscreenMtTransformMaterial
        self.openscreen_material_base = {"status":"1", "result_status":"1", \
                "result":{"pic_url":"https://feed-image.baidu.com/0/pic/70cda8fde693c1d88dc22b1f55a46702.jpg", \
                "width":640, "height":960, "mt_id":15203, "video_url": \
                "http://nadvideo2.baidu.com/85cfc9a9b4e99f1f05a5ecf3cabe6fa8_720_1280.mp4"}}
        self.mapper_openscreen_mt_transform_material_list = {'status': '0', 'mapper_result': []}
        self.mapper_openscreen_mt_transform_material_list['mapper_result'].append(self.openscreen_material_base)

        # material_content
        self.material_content_base = {"status":"1", "result_status":"1", \
                "result":{"material":"images:image':'http://big.jpg"}}
        self.mapper_material_content_list = {'status': '0', 'mapper_result': []}
        self.mapper_material_content_list['mapper_result'].append(self.material_content_base)

        # long_term_fea
        self.long_term_fea_base = {
            "status": "1",
            "result_status": "1",
            "result": {
                "fea": [
                    "search",
                    "browse",
                    "ad",
                ]
            }
        }
        self.mapper_long_term_fea_list = {'status': '0', 'mapper_result': []}
        self.mapper_long_term_fea_list['mapper_result'].append(self.long_term_fea_base)

        # haokan_long_term_fea
        self.haokan_long_term_fea_base = {
            "status": "1",
            "result_status": "1",
            "result": {
                "fea": [
                    "search",
                    "browse",
                    "ad",
                ]
            }
        }
        self.mapper_haokan_long_term_fea_list = {'status': '0', 'mapper_result': []}
        self.mapper_haokan_long_term_fea_list['mapper_result'].append(self.haokan_long_term_fea_base)

        # idea_historical_info
        self.idea_historical_info = {
            "status": "1",
            "result_status": "0",
            "result": {
                "display_num": 100
            }
        }
        self.mapper_idea_historical_info= {'status': '0', 'mapper_result': []}
        self.mapper_idea_historical_info['mapper_result'].append(self.idea_historical_info)

        # feed-mt-trans
        self.feed_mt_trans_base = {"status":"1", "result_status":"1", \
                "result":{"mt_id_ori":3176, "mt_id_overwrite":16515, \
                "mt_json_overwrite":'{"pictures":"http://aod-image.baidu.com/644267/01385"}',
                "discount_ratio": 1.0, "is_cpv_mode": 0,
                "is_filter": 0, "bid_discount_ratio": 1.0,
                "android_version":"0", "ios_version":"0"}}
        self.mapper_feed_mt_trans_list = {'status': '0', 'mapper_result': []}
        self.mapper_feed_mt_trans_list['mapper_result'].append(self.feed_mt_trans_base)

        # haokan-interest-feature
        self.haokan_interest_feature_base = {"status": "1", "result_status": "1",
                "result": {"interest_ids": [{"id": 18030000, "weight": 99},
                    {"id": 31025000, "weight": 90}]}}
        self.mapper_haokan_interest_feature_list = {'status': '0', 'mapper_result': []}
        self.mapper_haokan_interest_feature_list['mapper_result'].append(
                self.haokan_interest_feature_base)

        # new-haokan-interest-feature
        self.new_haokan_interest_feature_base = {"status": "1", "result_status": "1",
                "result": {"interest_ids": [{"id": 18030000, "weight": 99},
                    {"id": 31025000, "weight": 90}]}}
        self.mapper_new_haokan_interest_feature_list = {'status': '0', 'mapper_result': []}
        self.mapper_new_haokan_interest_feature_list['mapper_result'].append(
                self.new_haokan_interest_feature_base)

        # haokan-cuid-tag
        self.HaokanCuidTag_base = {"status": "1", "result_status": "1", "result": {"tag": 1}}
        self.mapper_HaokanCuidTag_list = {'status': '0', 'mapper_result': []}
        self.mapper_HaokanCuidTag_list['mapper_result'].append(self.HaokanCuidTag_base)

        # query-intent
        self.query_intent_base = {"status": "1", "result_status": "1",
                                  "result": {"query_item": [{"query": "zzzz1", "weight": 0.5}]}}
        self.mapper_query_intent_list = {'status': '0', 'mapper_result': []}
        self.mapper_query_intent_list['mapper_result'].append(self.otpa_package_base)

        # intent-model-shoubai
        self.intent_model_cuid_base = {"status": "1", "result_status": "1", "result": {"query": ["intent-model-shoubai"]}}
        self.mapper_intent_model_cuid_list = {'status': '0', 'mapper_result': []}
        self.mapper_intent_model_cuid_list['mapper_result'].append(self.intent_model_cuid_base)

        # passport-query 协同过滤
        self.passport_query_base = {"status": "1", "result_status": "1", "result": {"query": ["passport-query"]}}
        self.mapper_passport_query_list = {'status': '0', 'mapper_result': []}
        self.mapper_passport_query_list['mapper_result'].append(self.passport_query_base)

        # seq2query 时序
        self.seq_query_base = {"status": "1", "result_status": "1",
                "result": {"query": ["seq2query"]}}
        self.mapper_seq_query_list = {'status': '0', 'mapper_result': []}
        self.mapper_seq_query_list['mapper_result'].append(self.seq_query_base)

        # user2query history query
        self.user_query_base = {"status": "1", "result_status": "1",
                "result": {"query": ["user2query"]}}
        self.mapper_user_query_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_query_list['mapper_result'].append(self.user_query_base)

        #HistoryClickedAdSimilarity
        self.HistoryClickedAdSimilarity_base = {"status": "1", "result_status": "1",
                "result": {"similarity_scores": [0.0, 0.0, 0.0, 0.0]}}
        self.mapper_HistoryClickedAdSimilarity_list = {'status': '0', 'mapper_result': []}
        self.mapper_HistoryClickedAdSimilarity_list['mapper_result'].append(self.HistoryClickedAdSimilarity_base)

        #user_level
        self.UserLevel_base = {"status": "1", "result_status": "1",
                "result": {"level": 1}}
        self.mapper_UserLevel_list = {'status': '0', 'mapper_result': []}
        self.mapper_UserLevel_list['mapper_result'].append(self.UserLevel_base)


        #richq_adv_signs
        self.FeedAdvSign_base = {"status": "1", "result_status": "1",
                "result": {"adv_vector": [1.0, 2.0, 3.0]}}
        self.mapper_FeedAdvSign_list = {'status': '0', 'mapper_result': []}
        self.mapper_FeedAdvSign_list['mapper_result'].append(self.FeedAdvSign_base)

        #xbox_freq_control
        self.XboxFreqControl_base = {"status": "1", "result_status": "1",
                "result": {"sessionlog": [{"ideaid": 11111111111, "time": 111111111111}]}}
        self.mapper_XboxFreqControl_list = {'status': '0', 'mapper_result': []}
        self.mapper_XboxFreqControl_list['mapper_result'].append(self.XboxFreqControl_base)

        #async_req_next
        self.AsyncReqNext_base = {"status": "1", "result_status": "1",
                "result": {"async_req_next_list": [{"matchtype_bucketid": 101, "winfoid": 22222}]}}
        self.mapper_AsyncReqNext_list = {'status': '0', 'mapper_result': []}
        self.mapper_AsyncReqNext_list['mapper_result'].append(self.AsyncReqNext_base)


        #xbox_brand_freq_control
        self.XboxBrandFreqControl_base = {"status": "1", "result_status": "1",
                "result": {"brand_info": [{"sign": 123456, "freq": 1}]}}
        self.mapper_XboxBrandFreqControl_list = {'status': '0', 'mapper_result': []}
        self.mapper_XboxBrandFreqControl_list['mapper_result'].append(self.XboxBrandFreqControl_base)

        #user_model_attention_xbox
        self.UserModelAttention_base = {"status": "1", "result_status": "1",
			"result": {"update_time":123456788, \
                       "att_set": [{"att_term": "default_att_term", "weight": 0.44, "score": 0.66, \
                                    "shows_num": 123, "shows_timestamp": 123456788, \
                                    "click_num": 456, "click_timestamp": 123456787, \
                                    "last_click_show_num": 789, "cur_total_show": 1234, \
                                    "sum_show_bid": 23, "sum_click_bid": 45}]}}
        self.mapper_user_model_attention_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_model_attention_list['mapper_result'].append(self.UserModelAttention_base)

        #cuid_churn_ratio
        self.CuidChurnRatio_base = {"status": "1", "result_status": "1",\
                "result": {"churn_ratio": 0.9}}
        self.mapper_CuidChurnRatio_list = {'status': '0', 'mapper_result': []}
        self.mapper_CuidChurnRatio_list['mapper_result'].append(self.CuidChurnRatio_base)

        #cuid_richq_ratio
        self.UserRichqRatio_base = {"status": "1", "result_status": "1",\
                "result": {"richq_ratio": 0.9, "source": 1}}
        self.mapper_UserRichqRatio_list = {'status': '0', 'mapper_result': []}
        self.mapper_UserRichqRatio_list['mapper_result'].append(self.UserRichqRatio_base)

        # title2vec
        self.Title2Vec_base = {"status": "1", "result_status": "1",\
                "result": {"score": []}}
        self.mapper_Title2Vec_list = {'status': '0', 'mapper_result': []}
        self.mapper_Title2Vec_list['mapper_result'].append(self.Title2Vec_base)

        # cuid_refresh_pred
        self.Cuid2Refresh_base = {"status": "1", "result_status": "1",\
                "result": {"score": []}}
        self.mapper_Cuid2Refresh_list = {'status': '0', 'mapper_result': []}
        self.mapper_Cuid2Refresh_list['mapper_result'].append(self.Cuid2Refresh_base)

        #cuid_time_online
        self.CuidTimeOnline_base = {"status": "1", "result_status": "1",\
                "result": {"time_online": 10}}
        self.mapper_CuidTimeOnline_list = {'status': '0', 'mapper_result': []}
        self.mapper_CuidTimeOnline_list['mapper_result'].append(self.CuidTimeOnline_base)

        self.AndersenFeedImage_base = {"status":"1", "result_status":"1",\
                "result":{"img_json":"test_json"}}
        self.mapper_AndersenFeedImage_list = {'status': '0', 'mapper_result': []}
        self.mapper_AndersenFeedImage_list['mapper_result'].append(self.AndersenFeedImage_base)

        self.FeedDynamicAds_base = {"status":"1", "result_status":"1",\
                "result":{"content_json":"test_json"}}
        self.mapper_FeedDynamicAds_list = {'status': '0', 'mapper_result': []}
        self.mapper_FeedDynamicAds_list['mapper_result'].append(self.FeedDynamicAds_base)

        self.FeedDynamicImage_base = {"status":"1", "result_status":"1",\
                "result":{"img_info":[]}}
        self.mapper_FeedDynamicImage_list = {'status': '0', 'mapper_result': []}
        self.mapper_FeedDynamicImage_list['mapper_result'].append(self.FeedDynamicImage_base)

        # intent-model-multi
        self.intent_model_multi_base = {"status": "1", "result_status": "1", "result": {"items":[{"intent":"intent-cuid-multi", "branch":0, "weight":100}]}}
        self.mapper_intent_model_multi_list = {'status': '0', 'mapper_result': []}
        self.mapper_intent_model_multi_list['mapper_result'].append(self.intent_model_multi_base)

        # feed-cpm-server
        self.feed_cpm_server_base = {"status":"1", "result_status":"0", "result":{"acp":1.0, "tradeid":-1}}
        self.mapper_feed_cpm_server_list = {'status': '0', 'mapper_result': []}
        self.mapper_feed_cpm_server_list['mapper_result'].append(self.feed_cpm_server_base)

        # content-title 详情页标题触发
        self.feed_title_context_base = {"status": "1", "result_status": "1", \
            "result": {"query": ["content-title"]}}
        self.mapper_feed_title_context = {'status': '0', 'mapper_result': []}
        self.mapper_feed_title_context['mapper_result'].append(self.feed_title_context_base)

        # user-lda-ad
        self.user_lda_ad_base = {"status":"1",
                                 "result_status":"0",
                                 "result":{"lda_info_list":[{"vector_id":1, "weight":0.0}]}}
        self.mapper_user_lda_ad_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_lda_ad_list['mapper_result'].append(self.user_lda_ad_base)

        # user-lda-news
        self.user_lda_news_base = {"status":"1",
                                 "result_status":"0",
                                 "result":{"lda_info_news_list":[{"vector_id":1, "weight":0.0}]}}
        self.mapper_user_lda_news_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_lda_news_list['mapper_result'].append(self.user_lda_news_base)

        # CookieBrandCtrqRatio
        self.CookieBrandCtrqRatio_base = {"status":"1", "result_status":"0", \
                                       "result":{"ctrq_ratio":1.0}}
        self.mapper_CookieBrandCtrqRatio_list = {'status': '0', 'mapper_result': []}
        self.mapper_CookieBrandCtrqRatio_list['mapper_result'].append(self.CookieBrandCtrqRatio_base)

        # CookieTrade2CtrqRatio
        self.CookieTrade2CtrqRatio_base = {"status":"1", "result_status":"0", \
                                       "result":{"ctrq_ratio":1.0}}
        self.mapper_CookieTrade2CtrqRatio_list = {'status': '0', 'mapper_result': []}
        self.mapper_CookieTrade2CtrqRatio_list['mapper_result'].append(self.CookieTrade2CtrqRatio_base)

        # UserAdsVector
        self.UserAdsVector_base = {"status":"1", "result_status":"0", \
                                    "result":{"score": []}}
        self.mapper_UserAdsVector_list = {'status': '0', 'mapper_result': []}
        self.mapper_UserAdsVector_list['mapper_result'].append(self.UserAdsVector_base)

        # aod-user-replaceword
        self.aod_user_replaceword_base = {"status":"1",
                                   "result_status":"0",
                                   "result":{
                                       "anti_sex":"aod_anti_sex",
                                       "work_place":"aod_work_place",
                                       "hot_game":"aod_hot_game",
                                       "close_person":"aod_close_person",
                                       "money_scene":"aod_money_scene",
                                       "subway_station":"aod_subway_station",
                                       "social_circle":"aod_social_circle",
                                       "mall":"aod_mall"}}
        self.mapper_aod_user_replaceword_list = {'status': '0', 'mapper_result': []}
        self.mapper_aod_user_replaceword_list['mapper_result'].append(self.aod_user_replaceword_base)

       # UserPreferenceCtrl
        self.UserPreferenceCtrl_base = {"status":"1", "result_status":"0", \
                "result": {
                    "exit_ad_info":[{"id":"002", "id_type":1},
                        {"id":"2", "id_type":2},
                        {"id":"°???", "id_type":3},
                        {"id":"4", "id_type":4},
                        {"id":"5", "id_type":5},
                        {"id":"82", "id_type":6},
                        {"id":"8601", "id_type":7},
                        {"id":"860102", "id_type":8}]
                }}
        self.mapper_UserPreferenceCtrl_list = {'status': '0', 'mapper_result': []}
        self.mapper_UserPreferenceCtrl_list['mapper_result'].append(self.UserPreferenceCtrl_base)


        # ImageqCos
        self.ImageqCos_base = {"status":"1", "result_status":"0", \
                "result": {"cos": 0}}
        self.mapper_ImageqCos_list = {'status': '0', 'mapper_result': []}
        self.mapper_ImageqCos_list['mapper_result'].append(self.ImageqCos_base)

        # ImageqQualityCos
        self.ImageqQualityCos_base = {"status":"1", "result_status":"0", \
                "result": {"cos": 0}}
        self.mapper_ImageqQualityCos_list = {'status': '0', 'mapper_result': []}
        self.mapper_ImageqQualityCos_list['mapper_result'].append(self.ImageqQualityCos_base)

        # MtqMvqInnerProc
        self.MtqMvqInnerProc_base = {"status":"1", "result_status":"0", \
                "result": {"ctr_innerproc": 0, "cvr_innerproc":0}}
        self.mapper_MtqMvqInnerProc_list = {'status': '0', 'mapper_result': []}
        self.mapper_MtqMvqInnerProc_list['mapper_result'].append(self.MtqMvqInnerProc_base)

        # MtqMvqInnerProcQua
        self.MtqMvqInnerProcQua_base = {"status":"1", "result_status":"0", \
                "result": {"ctr_innerproc": 0, "cvr_innerproc":0}}
        self.mapper_MtqMvqInnerProcQua_list = {'status': '0', 'mapper_result': []}
        self.mapper_MtqMvqInnerProcQua_list['mapper_result'].append(self.MtqMvqInnerProcQua_base)

        # AdVectorCos
        self.AdVectorCos_base = {"status":"1", "result_status":"0", \
                "result": {"cos": 0}}
        self.mapper_AdVectorCos_list = {'status': '0', 'mapper_result': []}
        self.mapper_AdVectorCos_list['mapper_result'].append(self.AdVectorCos_base)

        #PcEeMtNew
        self.PcEeMtNew_base = {"status": "1", "result_status": "1",\
                "result": {"prog_title_info": [{"ele_sign":"", "title_sign":12345, "csid":"", "video_sign":0, "eshow":1, "click":1, "mt_id":16518, "pic_set":0, "cvr":1.0, "stage":1}], \
                "prog_video_info": [{"ele_sign":"", "title_sign":0, "csid":"321", "video_sign":321, "eshow":1, "click":1, "mt_id":16518, "pic_set":0, "cvr":1.0, "stage":1}], \
                "prog_pic_info": [{"ele_sign":"", "title_sign":0, "csid":"123%124%125", "video_sign":0, "eshow":1, "click":1, "mt_id":16515, "pic_set":0, "cvr":1.0, "stage":1}], \
                "prog_comb_info": [{"ele_sign":"12345$123%124%125", "title_sign":12345, "csid":"123%124%125", "video_sign":0, "eshow":1, "click":1, "mt_id":16515, "pic_set":0, "cvr":1.0, "stage":1}] \
                    }}
        self.mapper_PcEeMtNew_list = {'status': '0', 'mapper_result': []}
        self.mapper_PcEeMtNew_list['mapper_result'].append(self.PcEeMtNew_base)
        #ArchMaster
        self.ArchMaster_base = {"status": "1", "result_status": "1",\
                "result": {"arch_comb": [
                            {"strategy":1,
                            "source_csid":["1111", "2222", "3333"],
                            "source_video_sign":1234,
                            "target_etype":3,
                            "target_element_id":"1234",
                            "target_csid":["1111", "2222", "3333"],
                            "target_cisd_url":["www.pic1.com", "www.pic2.com", "www.pic3.com"],
                            "target_element_sign":1234,
                            "target_video_url":"www.video1.com",
                            "target_video_id":"1234",
                            "duriatuon":"22",
                            "high":300,
                            "width": 600,
                            "ex_content": ["content1", "content2", "content3"]}
                          ]}}
        self.mapper_ArchMaster_list = {'status': '0', 'mapper_result': []}
        self.mapper_ArchMaster_list['mapper_result'].append(self.ArchMaster_base)
        #ImageInfoFea
        self.ImageInfoFea_base = {"status": "1", "result_status": "1",\
                "result": {"image_fea": ["fea1", "fea2", "fea3", "fea4", "fea5", "fea6"]}}
        self.mapper_ImageInfoFea_list = {'status': '0', 'mapper_result': []}
        self.mapper_ImageInfoFea_list['mapper_result'].append(self.ImageInfoFea_base)

        self.LiveRoom_base = {"status": "1", "result_status": "1", "result": {"live_room_id":1}}
        self.mapper_LiveRoom_list = {'status': '0', 'mapper_result': []}
        self.mapper_LiveRoom_list['mapper_result'].append(self.LiveRoom_base)

        self.DxdOrderOpt_base = {"status": "1", "result_status": "1", 
                "result": {"search_key":"123",
                           "floating_button_url": "www.button.com",
                           "floating_detail_url": "www.detail.com",
                           "floating_price": 1.3,
                           "floating_icon": "123_icon",
                           "floating_title": "123_title",
                           "floating_origin_price": 2.3,
                           "floating_subtitle": "123_subtitle",
                           "floating_taglist": "123_taglist"}}
        self.mapper_DxdOrderOpt_list = {'status': '0', 'mapper_result': []}
        self.mapper_DxdOrderOpt_list['mapper_result'].append(self.DxdOrderOpt_base)

        self.UIDEmbed_base = {"status": "1", "result_status": "1", "result": {'uid_embed':''}}
        self.mapper_UIDEmbed_list = {'status': '0', 'mapper_result': []}
        self.mapper_UIDEmbed_list['mapper_result'].append(self.UIDEmbed_base)
       
        self.UIDEmbedShort_base = {"status": "1", "result_status": "1", "result": {'uid_embed':''}}
        self.mapper_UIDEmbedShort_list = {'status': '0', 'mapper_result': []}
        self.mapper_UIDEmbedShort_list['mapper_result'].append(self.UIDEmbedShort_base)

        #AdvAttention
        self.AdvAttention_base = {"status": "1", "result_status": "1",\
                "result": {"adv_attention": "default_adv_attention"}}
        self.mapper_AdvAttention_list = {'status': '0', 'mapper_result': []}
        self.mapper_AdvAttention_list['mapper_result'].append(self.AdvAttention_base)

        # adcpm_fea_info
        self.adcpm_fea_w_base = {"status":"1", "result_status":"0", \
                "result": {"fea_ratio": 0.123}}
        self.mapper_adcpm_fea_w_list = {'status': '0', 'mapper_result': []}
        self.mapper_adcpm_fea_w_list['mapper_result'].append(self.adcpm_fea_w_base)


        # AdClkSeq
        self.ad_clk_seq_base = {"status":"1", "result_status":"0", \
                "result": {"trade2_clk_seq":"8301%027001", \
                           "brand_clk_seq":"brand2%02brand1", \
                           "word_clk_seq":"title3%02title2%02title1"}}
        self.mapper_ad_clk_seq_list = {'status': '0', 'mapper_result': []}
        self.mapper_ad_clk_seq_list['mapper_result'].append(self.ad_clk_seq_base)

        # videoqmmdict
        self.videoqmmdict_base = {"status":"1", "result_status":"0", \
                "result": {"title_mmdict":"121,213,211", \
                           "video_mmdict":"1233,212,111"}}
        self.mapper_videoqmmdict_list = {'status': '0', 'mapper_result': []}
        self.mapper_videoqmmdict_list['mapper_result'].append(self.videoqmmdict_base)

        # videoqprofile
        self.videoqprofile_base = {"status":"1", "result_status":"0", \
                "result": {"history_shows_7day": "history_shows_7day", \
                            "history_fplays_7day": "history_fplays_7day", \
                            "history_clks_7day": "history_clks_7day", \
                            "seqs_time_bucket_clk_7day": "seqs_time_bucket_clk_7day", \
                            "history_splays_7day": "history_splays_7day", \
                            "profile_hour_show_splay_7day": "profile_hour_show_splay_7day", \
                            "profile_time_bucket_show_clk_3day": "profile_time_bucket_show_clk_3day", \
                            "profile_video_url_sign_show_clk_7day": "profile_video_url_sign_show_clk_7day", \
                            "profile_trade2_kuaihua_clk_7day": "profile_trade2_kuaihua_clk_7day", \
                            "profile_mt_id_kuaihua_clk_7day": "profile_mt_id_kuaihua_clk_7day", \
                            "profile_brand_kuaihua_clk_7day": "profile_brand_kuaihua_clk_7day", \
                            "profile_hour_show_clk_7day": "profile_hour_show_clk_7day", \
                            "haokan_emb": "1,2,3,4,5,6"}}
        self.mapper_videoqprofile_list = {'status': '0', 'mapper_result': []}
        self.mapper_videoqprofile_list['mapper_result'].append(self.videoqprofile_base)

        # uethreshold
        self.uethreshold_base = {
            "status": "1", "result_status": "0", \
            "result": {"entity_items": [{"entity": "entity1", "thr": 3}], \
                           "meg_trade_items": [{"trade2": 54321, "thr": 4.2}]}
        }
        self.mapper_uethreshold_list = {'status': '0', 'mapper_result': []}
        self.mapper_uethreshold_list['mapper_result'].append(self.uethreshold_base)

        # ocpc game favor cuid
        self.OcpcGameFavorCuid_base = {"status":"1", "result_status":"0", \
                "result": {"ocpc_favor_info": [{"cuid_tag_id":1,"favor_bid_ratio":1.0}]}}
        self.mapper_OcpcGameFavorCuid_list = {'status': '0', 'mapper_result': []}
        self.mapper_OcpcGameFavorCuid_list['mapper_result'].append(self.OcpcGameFavorCuid_base)

        # eplay_ideaid_30days
        self.eplay_ideaid_30days_base = {"status":"1", "result_status":"0", \
                "result": {"ideaid_list_30days":"1233,4566"}}
        self.mapper_eplayideaid30days_list = {'status': '0', 'mapper_result': []}
        self.mapper_eplayideaid30days_list['mapper_result'].append(self.eplay_ideaid_30days_base)

        # ideaid2quantid
        self.video_ideaid_quant_mmdict_base = {"status":"0", "result_status":"0", \
                "result": {"quant_category": "377", \
                    "recent24h_quantid": "377|0#178,377|1#0,377|2#206,377|3#168", \
                    "title_category": "256", \
                    "recent30d_title_mmdict": "256|0#179,256|1#1,256|2#207,256|3#169", \
                    "url_category": "345", \
                    "recent30d_url_mmdict": "345|0#180,345|1#2,345|2#208,345|3#170"}}
        self.mapper_videoideaidquantmmdict_list = {'status': '0', 'mapper_result': []}
        self.mapper_videoideaidquantmmdict_list['mapper_result'].append(self.video_ideaid_quant_mmdict_base)

        # attention_to_conv
        self.attention_conv_base = {"status": "1", "result_status": "1", "result": {"conv": "17_4"}}
        self.mapper_attention_conv_list = {'status': '0', 'mapper_result': []}
        self.mapper_attention_conv_list['mapper_result'].append(
                self.attention_conv_base)

        self.bes_interest_trans_to_as = {"status": "1", "result_status": "1",\
                     "result": {"interest_ids": []}}
        self.mapper_bes_interest_trans_to_as_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_interest_trans_to_as_list['mapper_result'].append(self.bes_interest_trans_to_as)

        # item2item
        self.cuid2unit_base = {"status":"1", "result_status":"0", \
                "result": {"vec_len": 128, "user_vector":[ \
                {"idx":"0", "weight": 1}, {"idx":"1", "weight":1}], \
                "cvr_vec_len": 128, "cvr_user_vector":{"idx":"0", "weight": 1}}}
        self.mapper_cuid2unit_list = {'status': '0', 'mapper_result': []}
        self.mapper_cuid2unit_list['mapper_result'].append(self.cuid2unit_base)
        self.cuid2ideaid_base = {"status":"1", "result_status":"0", \
                "result": {"vec_len": 128, "user_vector":[ \
                {"idx":"0", "weight": 1}, {"idx":"1", "weight":1}], \
                "cvr_vec_len": 128, "cvr_user_vector":{"idx":"0", "weight": 1}}}
        self.mapper_cuid2ideaid_list = {'status': '0', 'mapper_result': []}
        self.mapper_cuid2ideaid_list['mapper_result'].append(self.cuid2ideaid_base)

        self.bes_user_graph_base = {"status": "1", "result_status": "1",\
                "result": {"user_vector": []}}
        self.mapper_bes_user_graph_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_user_graph_list['mapper_result'].append(self.bes_user_graph_base)

        self.clique_graph_uservec_base = {"status": "1", "result_status": "1",\
            "result": {"user_vector": [], "similar_users": [], "user_tags":[], "user_labels":[], "user_profiles":[]}}
        self.mapper_clique_graph_uservec_list = {'status': '0', 'mapper_result': []}
        self.mapper_clique_graph_uservec_list['mapper_result'].append(self.clique_graph_uservec_base)

        self.bes_new_device_base = {"status": "1", "result_status": "1",\
            "result": {"first_pv_date": 0, "last_pv_date": 0, "user_tags":[], 
                    "wangzhuan_statistics":[], "hierarchy_trigger_signals":[]}}
        self.mapper_bes_new_device_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_new_device_list['mapper_result'].append(self.bes_new_device_base)

        #ActiveUserids
        self.active_blacklist_base = {"status": "1", "result_status": "1", \
                "result": {"userids": []}}
        self.mapper_active_blacklist_list = {'status': '0', 'mapper_result': []}
        self.mapper_active_blacklist_list['mapper_result'].append(self.active_blacklist_base)

        #EshowFreqControlCrowds
        self.eshow_freq_control_crowds_base = {"status": "1", "result_status": "1", \
                "result": {"eshow_freq_cnt": []}}
        self.mapper_eshow_freq_control_crowds_list = {'status': '0', 'mapper_result': []}
        self.mapper_eshow_freq_control_crowds_list['mapper_result'].append(self.eshow_freq_control_crowds_base)

        #BesIaaFreqCrowd
        self.bes_iaa_freq_crowd_base = {"status": "1", "result_status": "1", \
                "result": {"shuaci_pv": []}}
        self.mapper_bes_iaa_freq_crowd_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_iaa_freq_crowd_list['mapper_result'].append(self.bes_iaa_freq_crowd_base)

        #user_history_click
        self.user_history_click_base = {"status": "1", "result_status": "1",\
                 "result": {"query": []}}
        self.mapper_user_history_click_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_history_click_list['mapper_result'].append(self.user_history_click_base)

        #bes_yifang_crowdid
        self.bes_yifang_crowdid_list_base = {
            "status": "1", 
            "result_status": "1",   \
            "result": {"crowdid": []}}
        self.mapper_yifang_crowdid_list_list = {'status': '0', 'mapper_result': []}
        self.mapper_yifang_crowdid_list_list['mapper_result'].append(self.bes_yifang_crowdid_list_base)
        
        #bes_effectvie_inter_device_whitelist
        self.bes_effectvie_inter_device_white_base = {
                "status": "1", 
                "result_status": "1",   \
                "result": {"entity_id": []}}
        self.mapper_effectvie_inter_device_white_list = {'status': '0', 'mapper_result': []}
        self.mapper_effectvie_inter_device_white_list['mapper_result'].append(
                self.bes_effectvie_inter_device_white_base)

        #user_history_click_entity
        self.user_history_click_entity_base = {"status": "1", "result_status": "1",\
                 "result": {"bes_ad_click_entity_list": {"entity_agg_180days": []}}}
        self.mapper_user_history_click_entity_list = {'status': '0', 'mapper_result': []}
        self.mapper_user_history_click_entity_list['mapper_result'].append(self.user_history_click_entity_base)

        #shoubai_cache_bw
        self.shoubai_cache_bw_base = {"status": "1", "result_status": "1",\
                 "result": {"query": []}}
        self.mapper_shoubai_cache_bw_list = {'status': '0', 'mapper_result': []}
        self.mapper_shoubai_cache_bw_list['mapper_result'].append(self.shoubai_cache_bw_base)

        #FeedGraphUserVec
        self.feed_graph_user_vec_base = {"status": "1", "result_status": "1",\
                "result": {"version": 0, "dim": 4, "weight": []}}
        self.mapper_feed_graph_user_vec_list = {'status': '0', 'mapper_result': []}
        self.mapper_feed_graph_user_vec_list['mapper_result'].append(self.feed_graph_user_vec_base)

        #FeedGraphMtrUserVec
        self.feed_graph_material_user_vec_base = {"status": "1", "result_status": "1",\
                "result": {"version": 0, "dim": 4, "weight": []}}
        self.mapper_feed_graph_material_user_vec_list = {'status': '0', 'mapper_result': []}
        self.mapper_feed_graph_material_user_vec_list['mapper_result'].append(self.feed_graph_material_user_vec_base)

        #BesBsAssistq
        self.feed_bes_bs_assistq_base = {"status": "1", "result_status": "1",\
                "result": {"assistq": []}}
        self.mapper_eed_bes_bs_assistq_list = {'status': '0', 'mapper_result': []}
        self.mapper_eed_bes_bs_assistq_list['mapper_result'].append(self.feed_bes_bs_assistq_base)
        
        self.mapper_UserIntentionQuery_list = {'status': '0', 'mapper_result': []}
        self.mapper_UserIntentionQuery2Entity_list = {'status': '0', 'mapper_result': []}
        
        # feed_id_mapping
        self.RoiqFeaIdMapping_base = {"status": "1", "result_status": "0", "result": \
                {"mp_userid": 987654321, "mp_planid": 666555, "mp_unitid": 888777, "mp_ideaid": 222111, \
                    "mp_transid": 0, "mp_mtid": 0, "mp_brand": "-", "mp_title": "test_title5"}}

        self.mapper_RoiqFeaIdMapping_list = {'status': '0', 'mapper_result': []}
        self.mapper_RoiqFeaIdMapping_list['mapper_result'].append(self.RoiqFeaIdMapping_base)

	    # feedv2hmaterial
        self.feedv2hmaterial_base = {"status": "0", "result_status": "0",\
                "result": {"poster_ext":"www.baidu.com", "csid_ext":111, "csid":111,\
            "bottom_pic":"www.baidu.com", "cover_tag":1,\
            "width_heigth_ratio": 0.5, "right_margin_ratio":0.3, \
            "start_clip_ratio":0.0, "end_clip_ratio":0.0}}         
        self.mapper_feedv2hmaterial_list = {'status': '0', 'mapper_result': []}
        self.mapper_feedv2hmaterial_list['mapper_result'].append(self.feedv2hmaterial_base)

        # cuid_sequential_event
        self.CuidSequentialEvent_base = {"status": "1", "result_status": "1", "result": \
            {"show_list":1, "click_list":1, "conv_list":1}}
        self.mapper_CuidSequentialEvent_list = {'status': '0', 'mapper_result': []}
        self.mapper_CuidSequentialEvent_list['mapper_result'].append(self.CuidSequentialEvent_base)

        # ad_devid_matched_term
        self.AdDevIdMatchedTerm_base = {"status": "1", "result_status": "1", "result": \
            {"matched_term_2day_bes":"-", "matched_term_7day_bes":"-", "matched_term_14day_bes":"-", \
            "matched_term_30day_bes":"-", "matched_term_2day_mtj":"-", "matched_term_7day_mtj":"-",\
            "matched_term_14day_mtj":"-", "matched_term_30day_mtj":"-"}}
        self.mapper_AdDevIdMatchedTerm_list = {'status': '0', 'mapper_result': []}
        self.mapper_AdDevIdMatchedTerm_list['mapper_result'].append(self.AdDevIdMatchedTerm_base)

        self.mapper_AgileFeedbackControl_list = {'status': '0', 'mapper_result': []}
        self.mapper_BoostPv_list = {'status': '0', 'mapper_result': []}

        self.mapper_AcgCreditScore_list = {'status': '0', 'mapper_result': []}

        # novel_webp_video
        self.novel_webp_video_base = {"status":"1", "result_status":"1", \
                "result":{"resolution":"1", \
                          "aspect_ratio":"2", \
                          "key_frames":"3", \
                          "high_light_4s":"4", \
                          "high_light_4s_webp":"5"}}
        self.mapper_novel_webp_video_list = {'status': '0', 'mapper_result': []}
        self.mapper_novel_webp_video_list['mapper_result'].append(self.novel_webp_video_base)

        # style_optimization_ctrq
        self.style_optimization_ctrq_base = {"status":"1", "result_status":"1", \
                "result":{"ctrq":"1"}} 
        self.mapper_style_optimization_ctrq_list = {'status': '0', 'mapper_result': []}
        self.mapper_style_optimization_ctrq_list['mapper_result'].append(self.style_optimization_ctrq_base)

        # bes_cache_aware_xbox
        self.style_optimization_ctrq_base = {"status":"1", "result_status":"1", \
                "result":{"show":"10", "click":"1", "pred":"2", "weight_lr_person":"3", \
                            "weight_lr_basic":"4", "weight_mf":[]}} 
        self.mapper_bes_cache_aware_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_cache_aware_xbox_list['mapper_result'].append(self.style_optimization_ctrq_base)

        # bes_comp_level_aware_xbox
        self.xbox_comp_level_aware_base = {"status":"1", "result_status":"1", \
                "result":{"show":"10", "click":"1", "pred":"2", "weight_lr_person":"3", \
                            "weight_lr_basic":"4", "weight_mf":[]}} 
        self.mapper_bes_comp_level_aware_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_comp_level_aware_xbox_list['mapper_result'].append(self.xbox_comp_level_aware_base)

        # bes_winq_aware_xbox
        self.xbox_winq_aware_base = {"status":"1", "result_status":"1", \
                "result":{"show":"10", "click":"1", "pred":"2", "weight_lr_person":"3", \
                            "weight_lr_basic":"4", "weight_mf":[]}} 
        self.mapper_bes_winq_aware_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_winq_aware_xbox_list['mapper_result'].append(self.xbox_winq_aware_base)

        # bes_winq_aware_adx_xbox
        self.xbox_winq_aware_adx_base = {"status":"1", "result_status":"1", \
                "result":{"show":"10", "click":"1", "pred":"2", "weight_lr_person":"3", \
                            "weight_lr_basic":"4", "weight_mf":[]}} 
        self.mapper_bes_winq_aware_adx_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_winq_aware_adx_xbox_list['mapper_result'].append(self.xbox_winq_aware_adx_base)

        #bes_shop_xbox
        self.xbox_bes_shop_base = {"status": "0", "result_status": "0", \
                "result":{"bes_shop_bundle_id": "com.artfactory.vsmode", "bes_shop_market_id": "9", \
                            "bes_shop_app_name": "对战方块", "bes_shop_app_base_category": "休闲益智", \
                            "bes_shop_app_download_num": "0", "bes_shop_app_comment_score": "0", \
                            "bes_shop_app_comment_count": "0", "bes_shop_app_dev_name": "-", \
                            "bes_shop_app_size": "0", "bes_shop_is_sale": "0"}}
        self.mapper_bes_shop_xbox_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_shop_xbox_list['mapper_result'].append(self.xbox_bes_shop_base)

        self.mapper_GameCrowd_list = {'status': '0', 'mapper_result': []}
        self.mapper_AssistUnionModelQ_list = {'status': '0', 'mapper_result': []}
        self.mapper_assist_attention_list = {'status': '0', 'mapper_result': []}

        #FeedECommerceDeepcfqUserVec
        self.feed_e_commerce_deepcfq_user_vec_base = {"status": "1", "result_status": "1",\
                "result": {"version": 0, "dim": 4, "weight": []}}
        self.mapper_feed_e_commerce_deepcfq_user_vec_list = {'status': '0', 'mapper_result': []}
        self.mapper_feed_e_commerce_deepcfq_user_vec_list['mapper_result'].append(self. \
            feed_e_commerce_deepcfq_user_vec_base)

        #sdktime Profile
        self.mapper_xbox_bes_lp_sdktime_profile_base = {"status": "1", "result_status": "1",\
                "result":{"cmatch_lptime_profile": "-", \
                        "mt_id_lptime_profile": "-", \
                        "rank_lptime_profile": "-", \
                        "word_lptime_profile": "-", \
                        "winfoid_lptime_profile": "-", \
                        "userid_lptime_profile": "-", \
                        "brand_lptime_profile": "-", \
                        "company_lptime_profile": "-",\
                        "trans_type_lptime_profile": "-", \
                        "query_lptime_profile": "-", \
                        "title_lptime_profile": "-", \
                        "bidword_lptime_profile": "-", \
                        "trade1_lptime_profile": "-", \
                        "trade2_lptime_profile": "-", \
                        "unitid_lptime_profile": "-", \
                        "atid_lptime_profile": "-", \
                        "wnettype_lptime_profile": "-", \
                        "mining_type_lptime_profile": "-", \
                        "feed_csid_lptime_profile": "-", \
                        "video_id_lptime_profile": "-", \
                        "program_adv_flag_lptime_profile": "-", \
                        "feed_virtual_mt_ids_lptime_profile": "-", \
                        "feed_ad_entity_tag_lptime_profile": "-", \
                        "at_flag_lptime_profile": "2:111", \
                        "adv_nst_info_lptime_profile": "-"
                }}
        self.mapper_xbox_bes_lp_sdktime_profile_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_lp_sdktime_profile_list['mapper_result'].append(self. \
            mapper_xbox_bes_lp_sdktime_profile_base)

        self.mapper_xbox_bes_user_action_base = {"status": "1", "result_status": "1",\
                "result": {"bes_user_action_info": "-", "user_action_data": [], 
                           "k_appsid_visit_count": "-", "k_appsid_visit_days": "-",
                           "k_appsid_visit_days_last_week": "-", "k_appsid_visit_hours": "-", 
                           "k_appsid_visit_hours_last_week": "-", "k_appsid_visit_hours_by_weekday": "-",
                           "k_appsid_visit_gap_first_days": "-", "k_appsid_visit_gap_last_days": "-",
                           "k_novel_visit_days": "-", "k_novel_visit_hours": "-",
                           "k_shop_visit_days": "-", "k_shop_visit_gap_last_days": "-",
                           "k_shop_visit_top_freq_hour": "-"}}
        self.mapper_xbox_bes_user_action_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_user_action_list['mapper_result'].append(self. \
            mapper_xbox_bes_user_action_base)

        self.mapper_xbox_bes_user_action_exp_base = {"status": "1", "result_status": "1",\
                "result": {"appsid_visit_count":"",
                            "appsid_visit_days_last_week":"",
                            "appsid_visit_hours_last_week":"",
                            "appsid_top_freq_visit_hour":"",
                            "appsid_visit_hours_by_weekday":[""],
                            "appsid_visit_gap_first_days":"",
                            "appsid_visit_gap_last_days":"",
                            "novel_visit_days_last_week":"",
                            "novel_visit_hours_last_week":"",
                            "novel_visit_seq_last_week_by_time":"",
                            "novel_visit_hours_by_weekday":[""],
                            "novel_visit_gap_first_days":"",
                            "video_visit_hours_last_week":"",
                            "online_earning_visit_hours_last_week":"",
                            "shop_visit_days":"",
                            "shop_visit_hours":"",
                            "shop_visit_hours_last_week":"",
                            "other_visit_hours_by_weekday":[""],
                            "other_top_freq_visit_hour":"",
                            "other_visit_gap_first_days":"",
                            "trade_visit_count":"",
                            "visit_list":""}}
        self.mapper_xbox_bes_user_action_exp_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_user_action_exp_list['mapper_result'].append(self. \
            mapper_xbox_bes_user_action_exp_base)

        self.mapper_xbox_bes_long_gs_base = {"status": "1", "result_status": "1",\
                "result": {
                          "clk_session_cmatch": "test_",
                          "clk_session_trade2": "test_",
                          "clk_session_entity": "test_",
                          "clk_session_brand": "test_",
                          "clk_session_cate2": "test_",
                          "clk_session_actor_seller": "test_",
                          "cv_session_cmatch": "test_",
                          "cv_session_trade2": "test_",
                          "cv_session_entity": "test_",
                          "cv_session_brand": "test_",
                          "cv_session_cate2": "test_",
                          "cv_session_actor_seller": "test_",
                          "cv_session_cv_type": "test_"}}
        self.mapper_xbox_bes_long_gs_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_long_gs_list['mapper_result'].append(self.mapper_xbox_bes_long_gs_base)

        # cuidbook
        self.mapper_xbox_bes_cuidbook_base = {"status": "1", "result_status": "1",\
                "result":{"game_pay_name": "-", \
                        "game_pay_name_count": "-", \
                        "game_pay_name_value": "-", \
                        "game_pay_category": "-", \
                        "game_clk_name": "-", \
                        "game_clk_name_count": "-", \
                        "game_clk_category": "-", \
                        "game_activate_name": "-",\
                        "game_activate_name_count": "-", \
                        "game_activate_category": "-", \
                        "game_query_name": "-", \
                        "game_query_name_count": "-", \
                        "game_query_category": "-", \
                        "game_applist_name_install_longdays": "-", \
                        "game_applist_name_install_longdays_count": "-", \
                        "game_applist_category_install_longdays": "-", \
                        "game_ry_fh_game_label_weight_longdays": "-"
                }}
        self.mapper_xbox_bes_cuidbook_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_cuidbook_list['mapper_result'].append(self. \
            mapper_xbox_bes_cuidbook_base)

        # cuidbook all trade
        self.mapper_xbox_bes_at_cuidbook_base = {"status": "1", "result_status": "1",\
                "result":{"pay_name": "-", \
                    "pay_name_count": "-", \
                    "pay_category": "-", \
                    "pay_name_value": "-", \
                    "clk_name": "-", \
                    "clk_name_count": "-", \
                    "clk_category": "-", \
                    "active_name": "-", \
                    "active_name_count": "-", \
                    "active_category": "-", \
                    "query_name": "-", \
                    "query_name_count": "-", \
                    "query_name_category": "-", \
                    "game_applist_name_install_longdays": "-", \
                    "game_applist_name_install_longdays_count": "-", \
                    "game_applist_category_install_longdays": "-", \
                    "game_model_result_mohuan": "-", \
                    "game_model_result_xianxia": "-", \
                    "game_model_result_buyu": "-", \
                    "game_model_result_celv": "-", \
                    "game_model_result_chuanqi": "-", \
                    "game_ry_fh_game_label_weight_longdays": "-", \
                    "game_ry1q2q_pay_level_longdays": "-", \
                    "game_gdt_result_pay_label_months": "-", \
                    "game_gdt_result_pay_class_months": "-", \
                    "game_name_app_stay_times": "-", \
                    "game_name_app_stay_times_count": "-", \
                    "game_cate_app_stay_times": "-", \
                    "game_name_app_start_up": "-", \
                    "game_name_app_start_up_count": "-", \
                    "game_cate_app_start_up": "-", \
                    "game_sdk_total_profile": "-", \
                    "game_sdk_cmatch_profile": "-", \
                    "game_sdk_trade_profile": "-", \
                    "game_sdk_brand_profile": "-", \
                    "game_sdk_apppkg_profile": "-", \
                    "game_sdk_gamename_profile": "-", \
                    "game_sdk_gametag_profile": "-", \
                    "commerce_pay_name": "-", \
                    "commerce_pay_name_count": "-", \
                    "commerce_pay_category": "-", \
                    "commerce_collect_name": "-", \
                    "commerce_collect_name_count": "-", \
                    "commerce_collect_category": "-", \
                    "commerce_add_name": "-", \
                    "commerce_add_name_count": "-", \
                    "commerce_add_category": "-", \
                    "novel_diaoqi_category": "-", \
                    "novel_diaoqi_category_count": "-", \
                    "novel_fans_category": "-", \
                    "novel_fans_category_count": "-", \
                    "novel_read_name": "-", \
                    "novel_read_name_count": "-", \
                    "novel_read_category": "-", \
                    "ad_entity_category": "-", \
                    "qimao_fea0": "-", \
                    "qimao_fea1": "-", \
                    "qimao_fea2": "-", \
                    "qimao_fea3 ": "-"
                }}
        self.mapper_xbox_bes_at_cuidbook_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_at_cuidbook_list['mapper_result'].append(self. \
            mapper_xbox_bes_at_cuidbook_base)     

        # ad_entity
        self.mapper_xbox_bes_ad_entity_base = {"status": "1", "result_status": "1",\
                "result":{"ad_entity_category": "-"
                }}
        self.mapper_xbox_bes_ad_entity_list = {'status': '0', 'mapper_result': []}
        self.mapper_xbox_bes_ad_entity_list['mapper_result'].append(self. \
            mapper_xbox_bes_ad_entity_base)


        #u2i_small_model
        self.mapper_bes_recall_u2i_small_model_base = {
            "status": "1", 
            "result_status": "1",
            "result":{
                "model_vector": [{"q_name": "123", "vector": [], "qtype": "1"}]
            }
        }
        self.mapper_bes_recall_u2i_small_model_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_recall_u2i_small_model_list['mapper_result'].append(self. \
            mapper_bes_recall_u2i_small_model_base)

        #bes_aigc_title
        self.mapper_bes_aigc_title_base = {
            "status": "1", 
            "result_status": "1",
            "result":{
                "title_list": []
            }
        }
        self.mapper_bes_aigc_title_list = {'status': '0', 'mapper_result': []}
        self.mapper_bes_aigc_title_list['mapper_result'].append(self. \
            mapper_bes_aigc_title_base)

    def loadFromObj(self, obj):
        self.mapper_shantou_adrest_list = obj.mapper_shantou_adrest_list
        self.mapper_shantou_adrest_new_list = obj.mapper_shantou_adrest_new_list
        self.mapper_store_adrest_list = obj.mapper_store_adrest_list
        self.mapper_intent_model_list = obj.mapper_intent_model_list
        self.mapper_intent_model_passport_list = obj.mapper_intent_model_passport_list
        self.mapper_pvr_dict_545_list = obj.mapper_pvr_dict_545_list
        self.mapper_query_package_list = obj.mapper_query_package_list
        self.mapper_deep_intentq_user_list = obj.mapper_deep_intentq_user_list
        self.mapper_deep_intentq_query_list = obj.mapper_deep_intentq_query_list
        self.mapper_otpa_package_list = obj.mapper_otpa_package_list
        self.mapper_audience_retarget_package_list = obj.mapper_audience_retarget_package_list
        self.mapper_feedbes_xbox_list = obj.mapper_feedbes_xbox_list
        self.mapper_query_intent_list = obj.mapper_query_intent_list
        self.mapper_intent_model_cuid_list = obj.mapper_intent_model_cuid_list
        self.mapper_passport_query_list = obj.mapper_passport_query_list
        self.mapper_intent_model_multi_list = obj.mapper_intent_model_multi_list
        self.mapper_seq_query_list = obj.mapper_seq_query_list
        self.mapper_feed_cpm_server_list = obj.mapper_feed_cpm_server_list
        self.mapper_user_query_list = obj.mapper_user_query_list
        self.mapper_feed_title_context = obj.mapper_feed_title_context
        self.mapper_user_lda_ad_list = obj.mapper_user_lda_ad_list
        self.mapper_user_lda_news_list = obj.mapper_user_lda_news_list
        self.mapper_CookieBrandCtrqRatio_list = obj.mapper_CookieBrandCtrqRatio_list
        self.mapper_CookieTrade2CtrqRatio_list = obj.mapper_CookieTrade2CtrqRatio_list
        self.mapper_UserAdsVector_list = obj.mapper_UserAdsVector_list
        self.mapper_aod_user_replaceword_list = obj.mapper_aod_user_replaceword_list
        self.mapper_video_feature_list = obj.mapper_video_feature_list
        self.mapper_long_term_fea_list = obj.mapper_long_term_fea_list
        self.mapper_haokan_long_term_fea_list = obj.mapper_haokan_long_term_fea_list
        self.mapper_idea_historical_info = obj.mapper_idea_historical_info
        self.mapper_video_ad_sem_vec_list = obj.mapper_video_ad_sem_vec_list
        self.mapper_ideaid_material_list = obj.mapper_ideaid_material_list
        self.mapper_xbox_positionq_info_list = obj.mapper_xbox_positionq_info_list
        self.mapper_game_interest_query_dict_info_list = obj.mapper_game_interest_query_dict_info_list
        self.mapper_quit_support_cuid_whitelist_info_list = obj.mapper_quit_support_cuid_whitelist_info_list
        self.mapper_xbox_novel_scene_list = obj.mapper_xbox_novel_scene_list
        self.mapper_xbox_pc_window_trans_list = obj.mapper_xbox_pc_window_trans_list
        self.mapper_xbox_bes_user2attention_list = obj.mapper_xbox_bes_user2attention_list
        self.mapper_xbox_bes_clk_conv_profile_list = obj.mapper_xbox_bes_clk_conv_profile_list
        self.mapper_xbox_bes_mtj_profile_list = obj.mapper_xbox_bes_mtj_profile_list
        self.mapper_xbox_bes_interested_term_list = obj.mapper_xbox_bes_interested_term_list
        self.mapper_xbox_bes_trade_game_profile_list = obj.mapper_xbox_bes_trade_game_profile_list
        self.mapper_bes_mt_transform_material_list = obj.mapper_bes_mt_transform_material_list
        self.mapper_openscreen_mt_transform_material_list = obj.mapper_openscreen_mt_transform_material_list
        self.mapper_material_content_list = obj.mapper_material_content_list
        self.mapper_feed_mt_trans_list = obj.mapper_feed_mt_trans_list
        self.mapper_HistoryClickedAdSimilarity_list = obj.mapper_HistoryClickedAdSimilarity_list
        self.mapper_UserLevel_list = obj.mapper_UserLevel_list
        self.mapper_FeedAdvSign_list = obj.mapper_FeedAdvSign_list
        self.mapper_haokan_interest_feature_list = obj.mapper_haokan_interest_feature_list
        self.mapper_new_haokan_interest_feature_list = obj.mapper_new_haokan_interest_feature_list
        self.mapper_CuidChurnRatio_list = obj.mapper_CuidChurnRatio_list
        self.mapper_UserRichqRatio_list = obj.mapper_UserRichqRatio_list
        self.mapper_Title2Vec_list = obj.mapper_Title2Vec_list
        self.mapper_Cuid2Refresh_list = obj.mapper_Cuid2Refresh_list
        self.mapper_CuidTimeOnline_list = obj.mapper_CuidTimeOnline_list
        self.mapper_AndersenFeedImage_list = obj.mapper_AndersenFeedImage_list
        self.mapper_XboxFreqControl_list = obj.mapper_XboxFreqControl_list
        self.mapper_AsyncReqNext_list = obj.mapper_AsyncReqNext_list
        self.mapper_XboxBrandFreqControl_list = obj.mapper_XboxBrandFreqControl_list
        self.mapper_UserPreferenceCtrl_list = obj.mapper_UserPreferenceCtrl_list
        self.mapper_ImageqCos_list = obj.mapper_ImageqCos_list
        self.mapper_ImageqQualityCos_list = obj.mapper_ImageqQualityCos_list
        self.mapper_MtqMvqInnerProc_list = obj.mapper_MtqMvqInnerProc_list
        self.mapper_MtqMvqInnerProcQua_list = obj.mapper_MtqMvqInnerProcQua_list
        self.mapper_AdVectorCos_list = obj.mapper_AdVectorCos_list
        self.mapper_FeedDynamicAds_list = obj.mapper_FeedDynamicAds_list
        self.mapper_PcEeMtNew_list = obj.mapper_PcEeMtNew_list
        self.mapper_ArchMaster_list = obj.mapper_ArchMaster_list
        self.mapper_FeedDynamicImage_list = obj.mapper_FeedDynamicImage_list
        self.mapper_ImageInfoFea_list = obj.mapper_ImageInfoFea_list
        self.mapper_LiveRoom_list = obj.mapper_LiveRoom_list
        self.mapper_DxdOrderOpt_list = obj.mapper_DxdOrderOpt_list
        self.mapper_UIDEmbed_list = obj.mapper_UIDEmbed_list
        self.mapper_UIDEmbedShort_list = obj.mapper_UIDEmbedShort_list
        self.mapper_AdvAttention_list = obj.mapper_AdvAttention_list
        self.mapper_user_model_attention_list = obj.mapper_user_model_attention_list
        self.mapper_adcpm_fea_w_list = obj.mapper_adcpm_fea_w_list
        self.mapper_ad_clk_seq_list = obj.mapper_ad_clk_seq_list
        self.mapper_videoqmmdict_list = obj.mapper_videoqmmdict_list
        self.mapper_videoqprofile_list = obj.mapper_videoqprofile_list
        self.mapper_uethreshold_list = obj.mapper_uethreshold_list
        self.mapper_BesSdkApplist_list = obj.mapper_BesSdkApplist_list
        self.mapper_OcpcGameFavorCuid_list = obj.mapper_OcpcGameFavorCuid_list
        self.mapper_eplayideaid30days_list = obj.mapper_eplayideaid30days_list
        self.mapper_videoideaidquantmmdict_list = obj.mapper_videoideaidquantmmdict_list
        self.mapper_TiebaBrandWeight_list = obj.mapper_TiebaBrandWeight_list
        self.mapper_bes_interest_trans_to_as_list = obj.mapper_bes_interest_trans_to_as_list
        self.mapper_TiebaCuidIgnoreAds_list = obj.mapper_TiebaCuidIgnoreAds_list
        self.mapper_NovelDynamicInterval_list = obj.mapper_NovelDynamicInterval_list
        self.mapper_HaokanCuidTag_list = obj.mapper_HaokanCuidTag_list
        self.mapper_attention_conv_list = obj.mapper_attention_conv_list
        self.mapper_cuid2unit_list = obj.mapper_cuid2unit_list
        self.mapper_bes_user_graph_list = obj.mapper_bes_user_graph_list
        self.mapper_clique_graph_uservec_list = obj.mapper_clique_graph_uservec_list
        self.mapper_bes_new_device_list = obj.mapper_bes_new_device_list
        self.mapper_active_blacklist_list = obj.mapper_active_blacklist_list
        self.mapper_eshow_freq_control_crowds_list = obj.mapper_eshow_freq_control_crowds_list
        self.mapper_bes_iaa_freq_crowd_list = obj.mapper_bes_iaa_freq_crowd_list
        self.mapper_feed_graph_user_vec_list = obj.mapper_feed_graph_user_vec_list
        self.mapper_feed_graph_material_user_vec_list = obj.mapper_feed_graph_material_user_vec_list
        self.mapper_user_history_click_list = obj.mapper_user_history_click_list
        self.mapper_user_history_click_entity_list = obj.mapper_user_history_click_entity_list
        self.mapper_shoubai_cache_bw_list = obj.mapper_shoubai_cache_bw_list
        self.mapper_eed_bes_bs_assistq_list = obj.mapper_eed_bes_bs_assistq_list
        self.mapper_BesQueryProfile3day_list = obj.mapper_BesQueryProfile3day_list
        self.mapper_BesQueryProfile7day_list = obj.mapper_BesQueryProfile7day_list
        self.mapper_BesQueryProfile15day_list = obj.mapper_BesQueryProfile15day_list
        self.mapper_BesQueryProfile30day_list = obj.mapper_BesQueryProfile30day_list
        self.mapper_CuidPostCtrGroup_list = obj.mapper_CuidPostCtrGroup_list
        self.mapper_UserIntentionQuery_list = obj.mapper_UserIntentionQuery_list
        self.mapper_UserIntentionQuery2Entity_list = obj.mapper_UserIntentionQuery2Entity_list
        self.mapper_cuid2ideaid_list = obj.mapper_cuid2ideaid_list
        self.mapper_RoiqFeaIdMapping_list = obj.mapper_RoiqFeaIdMapping_list
        self.mapper_feedv2hmaterial_list = obj.mapper_feedv2hmaterial_list
        self.mapper_AgileFeedbackControl_list = obj.mapper_AgileFeedbackControl_list
        self.mapper_BoostPv_list = obj.mapper_BoostPv_list
        self.mapper_AcgCreditScore_list = obj.mapper_AcgCreditScore_list
        self.mapper_CuidSequentialEvent_list = obj.mapper_CuidSequentialEvent_list
        self.mapper_AdDevIdMatchedTerm_list = obj.mapper_AdDevIdMatchedTerm_list
        self.mapper_novel_webp_video_list = obj.mapper_novel_webp_video_list
        self.mapper_GameCrowd_list = obj.mapper_GameCrowd_list
        self.mapper_AssistUnionModelQ_list = obj.mapper_AssistUnionModelQ_list
        self.mapper_assist_attention_list = obj.mapper_assist_attention_list
        self.mapper_feed_e_commerce_deepcfq_user_vec_list = obj.mapper_feed_e_commerce_deepcfq_user_vec_list
        self.mapper_style_optimization_ctrq_list = obj.mapper_style_optimization_ctrq_list
        self.mapper_xbox_bes_lp_sdktime_profile_list = obj.mapper_xbox_bes_lp_sdktime_profile_list
        self.mapper_xbox_bes_cuidbook_list = obj.mapper_xbox_bes_cuidbook_list
        self.mapper_xbox_bes_at_cuidbook_list = obj.mapper_xbox_bes_at_cuidbook_list
        self.mapper_xbox_bes_ad_entity_list = obj.mapper_xbox_bes_ad_entity_list
        self.mapper_bes_cache_aware_xbox_list = obj.mapper_bes_cache_aware_xbox_list
        self.mapper_bes_comp_level_aware_xbox_list = obj.mapper_bes_comp_level_aware_xbox_list
        self.mapper_bes_winq_aware_xbox_list = obj.mapper_bes_winq_aware_xbox_list
        self.mapper_bes_winq_aware_adx_xbox_list = obj.mapper_bes_winq_aware_adx_xbox_list
        self.mapper_bes_shop_xbox_list = obj.mapper_bes_shop_xbox_list
        self.mapper_xbox_bes_user_action_list = obj.mapper_xbox_bes_user_action_list
        self.mapper_xbox_bes_user_action_exp_list = obj.mapper_xbox_bes_user_action_exp_list
        self.mapper_xbox_bes_long_gs_list = obj.mapper_xbox_bes_long_gs_list
        self.mapper_bes_recall_u2i_small_model_list = obj.mapper_bes_recall_u2i_small_model_list
        self.mapper_bes_aigc_title_list = obj.mapper_bes_aigc_title_list
        self.mapper_yifang_crowdid_list_list = obj.mapper_yifang_crowdid_list_list
        self.mapper_effectvie_inter_device_white_list = obj.mapper_effectvie_inter_device_white_list

    def toString(self):
        #idea注释
        str_content = 'intent-model-cuid\t'
        str_content += json.dumps(self.mapper_intent_model_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nintent-model-passport\t'
        str_content += json.dumps(self.mapper_intent_model_passport_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\npvr-dict-545\t'
        str_content += json.dumps(self.mapper_pvr_dict_545_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nintent-model-shoubai\t'
        str_content += json.dumps(self.mapper_intent_model_cuid_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        # str_content += '\nquery-trade\t'
        # str_content += json.dumps(self.mapper_query_trade_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\npassport-query\t'
        str_content += json.dumps(self.mapper_passport_query_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nintent-model-multi\t'
        str_content += json.dumps(self.mapper_intent_model_multi_list, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nquery-package\t'
        str_content += json.dumps(self.mapper_query_package_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nvideo-feature\t'
        str_content += json.dumps(self.mapper_video_feature_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nvideo-feature-2\t'
        str_content += json.dumps(self.mapper_haokan_interest_feature_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nvideo-feature-2-new\t'
        str_content += json.dumps(self.mapper_new_haokan_interest_feature_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nvideo-ad-sem-vec\t'
        str_content += json.dumps(self.mapper_video_ad_sem_vec_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nideaid_material\t'
        str_content += json.dumps(self.mapper_ideaid_material_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-user2ad-dict\t'
        str_content += json.dumps(self.mapper_xbox_novel_scene_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\npc-window-trans\t'
        str_content += json.dumps(self.mapper_xbox_pc_window_trans_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-user2attention-dict\t'
        str_content += json.dumps(self.mapper_xbox_bes_user2attention_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-clk-conv-profile-dict\t'
        str_content += json.dumps(self.mapper_xbox_bes_clk_conv_profile_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-mtj-profile-xbox\t'
        str_content += json.dumps(self.mapper_xbox_bes_mtj_profile_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-interested-term-xbox\t'
        str_content += json.dumps(self.mapper_xbox_bes_interested_term_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbes-trade-game-profile-xbox\t'
        str_content += json.dumps(self.mapper_xbox_bes_trade_game_profile_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nPositionqUserInfo\t'
        str_content += json.dumps(self.mapper_xbox_positionq_info_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nGameInterestQueryDict\t'
        str_content += json.dumps(self.mapper_game_interest_query_dict_info_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nQuitSupportCuidDict\t'
        str_content += json.dumps(self.mapper_quit_support_cuid_whitelist_info_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nBesMtTransformMaterial\t'
        str_content += json.dumps(self.mapper_bes_mt_transform_material_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nOpenscreenMtTransformMaterial\t'
        str_content += json.dumps(self.mapper_openscreen_mt_transform_material_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nmaterial_content\t'
        str_content += json.dumps(self.mapper_material_content_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nfeed-mt-trans\t'
        str_content += json.dumps(self.mapper_feed_mt_trans_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nDeepIntentQUser\t'
        str_content += json.dumps(self.mapper_deep_intentq_user_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nDeepIntentQQuery\t'
        str_content += json.dumps(self.mapper_deep_intentq_query_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\notpa-retargeting\t'
        str_content += json.dumps(self.mapper_otpa_package_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nbesq-profile-xbox\t'
        str_content += json.dumps(self.mapper_feedbes_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\naudience-target\t'
        str_content += json.dumps(self.mapper_audience_retarget_package_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nquery-to-intents\t'
        str_content += json.dumps(self.mapper_query_intent_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nseq2query\t'
        str_content += json.dumps(self.mapper_seq_query_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nfeed-cpm-server\t'
        str_content += json.dumps(self.mapper_feed_cpm_server_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nuser2query\t'
        str_content += json.dumps(self.mapper_user_query_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nfeed-title-context\t'
        str_content += json.dumps(self.mapper_feed_title_context, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nuser-lda-ad\t'
        str_content += json.dumps(self.mapper_user_lda_ad_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nuser-lda-news\t'
        str_content += json.dumps(self.mapper_user_lda_news_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nCookieBrandCtrqRatio\t'
        str_content += json.dumps(self.mapper_CookieBrandCtrqRatio_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\nuser-lp-vector\t'
        str_content += json.dumps(self.mapper_UserAdsVector_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nCookieTrade2CtrqRatio\t'
        str_content += json.dumps(self.mapper_CookieTrade2CtrqRatio_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\naod-user-replaceword\t'
        str_content += json.dumps(self.mapper_aod_user_replaceword_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nHistoryClickedAdSimilarity\t'
        str_content += json.dumps(self.mapper_HistoryClickedAdSimilarity_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nUserLevel\t'
        str_content += json.dumps(self.mapper_UserLevel_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nFeedAdvSign\t'
        str_content += json.dumps(self.mapper_FeedAdvSign_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nCuidChurnRatio\t'
        str_content += json.dumps(self.mapper_CuidChurnRatio_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nUserRichqRatio\t'
        str_content += json.dumps(self.mapper_UserRichqRatio_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nTitle2Vec\t'
        str_content += json.dumps(self.mapper_Title2Vec_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\ncuidRefreshPred\t'
        str_content += json.dumps(self.mapper_Cuid2Refresh_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nCuidTimeOnline\t'
        str_content += json.dumps(self.mapper_CuidTimeOnline_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nAndersenFeedImage\t'
        str_content += json.dumps(self.mapper_AndersenFeedImage_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nUserSession\t'
        str_content += json.dumps(self.mapper_XboxFreqControl_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nAsync_Req_Next\t'
        str_content += json.dumps(self.mapper_AsyncReqNext_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += "\nintent-ann-1\t"
        str_content += json.dumps(self.mapper_UserPreferenceCtrl_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nUserSessionBrand\t'
        str_content += json.dumps(self.mapper_XboxBrandFreqControl_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nfeedtitlev\t'
        str_content += json.dumps(self.mapper_AdVectorCos_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nfeedimagev\t'
        str_content += json.dumps(self.mapper_ImageqCos_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nFeedMTQadv\t'
        str_content += json.dumps(self.mapper_ImageqQualityCos_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nFeedMTQadv_mtv\t'
        str_content += json.dumps(self.mapper_MtqMvqInnerProc_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nFeedMTQadv_mtv_qua\t'
        str_content += json.dumps(self.mapper_MtqMvqInnerProcQua_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nFeedDynamicAds\t'
        str_content += json.dumps(self.mapper_FeedDynamicAds_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nfeed-dynamic-image\t'
        str_content += json.dumps(self.mapper_FeedDynamicImage_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nPcEeMtNew\t'
        str_content += json.dumps(self.mapper_PcEeMtNew_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nArchMaster\t'
        str_content += json.dumps(self.mapper_ArchMaster_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nfeed-image-fea\t'
        str_content += json.dumps(self.mapper_ImageInfoFea_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nliveroom\t'
        str_content += json.dumps(self.mapper_LiveRoom_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\ndxd-order-opt\t'
        str_content += json.dumps(self.mapper_DxdOrderOpt_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nuid-embed\t'
        str_content += json.dumps(self.mapper_UIDEmbed_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nuid-embed-short\t'
        str_content += json.dumps(self.mapper_UIDEmbedShort_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nad_attention\t'
        str_content += json.dumps(self.mapper_AdvAttention_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nlong_term_fea\t'
        str_content += json.dumps(self.mapper_long_term_fea_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nhaokan_long_term_fea\t'
        str_content += json.dumps(self.mapper_haokan_long_term_fea_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nidea_historical_info\t'
        str_content += json.dumps(self.mapper_idea_historical_info,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nuser_model_attention\t'
        str_content += json.dumps(self.mapper_user_model_attention_list,
                                  ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nxbox-adcpm-fea-dict\t'
        str_content += json.dumps(self.mapper_adcpm_fea_w_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nad-clk-seq\t'
        str_content += json.dumps(self.mapper_ad_clk_seq_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nvideoq-mmdict\t'
        str_content += json.dumps(self.mapper_videoqmmdict_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nvideoq-profile\t'
        str_content += json.dumps(self.mapper_videoqprofile_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nue-threshold\t'
        str_content += json.dumps(self.mapper_uethreshold_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nvideoasq-for-exp\t'
        str_content += json.dumps(self.mapper_eplayideaid30days_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'

        str_content += '\nvideo-simple\t'
        str_content += json.dumps(self.mapper_videoideaidquantmmdict_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'


        str_content += '\nBesSdkApplist\t'
        str_content += json.dumps(self.mapper_BesSdkApplist_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nBesQueryProfile3day\t'
        str_content += json.dumps(self.mapper_BesQueryProfile3day_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nBesQueryProfile7day\t'
        str_content += json.dumps(self.mapper_BesQueryProfile7day_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nBesQueryProfile15day\t'
        str_content += json.dumps(self.mapper_BesQueryProfile15day_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nBesQueryProfile30day\t'
        str_content += json.dumps(self.mapper_BesQueryProfile30day_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nCuidPostCtrGroup\t'
        str_content += json.dumps(self.mapper_CuidPostCtrGroup_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nOcpcGameFavorCuid\t'
        str_content += json.dumps(self.mapper_OcpcGameFavorCuid_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nTiebaBrandWeight\t'
        str_content += json.dumps(self.mapper_TiebaBrandWeight_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nTiebaCuidIgnoreAds\t'
        str_content += json.dumps(self.mapper_TiebaCuidIgnoreAds_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nNovelDynamicInterval\t'
        str_content += json.dumps(self.mapper_NovelDynamicInterval_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nHaokanCuidTagXbox\t'
        str_content += json.dumps(self.mapper_HaokanCuidTag_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nbesInterestTransToAs\t'
        str_content += json.dumps(self.mapper_bes_interest_trans_to_as_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += '\n'
        str_content += '\nFeedAttentionConv\t'
        str_content += json.dumps(self.mapper_attention_conv_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nbesUserGraph\t'
        str_content += json.dumps(self.mapper_bes_user_graph_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nclique_graph_uservec\t'
        str_content += json.dumps(self.mapper_clique_graph_uservec_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nbes_new_device\t'
        str_content += json.dumps(self.mapper_bes_new_device_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nactive-blacklist\t'
        str_content += json.dumps(self.mapper_active_blacklist_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\neshow-freq-control-crowds\t'
        str_content += json.dumps(self.mapper_eshow_freq_control_crowds_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nbes-iaa\t'
        str_content += json.dumps(self.mapper_bes_iaa_freq_crowd_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nbes-goldengate-eureka\t'
        str_content += json.dumps(self.mapper_user_history_click_list,
                 ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nuser-center-bes-ad-entity\t'
        str_content += json.dumps(self.mapper_user_history_click_entity_list,
                 ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nfeedbesq-profile-table-exp\t'
        str_content += json.dumps(self.mapper_shoubai_cache_bw_list,
                 ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nvideo-user-query\t'
        str_content += json.dumps(self.mapper_feed_graph_user_vec_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"
        str_content += '\nuser2ad-haokan\t'
        str_content += json.dumps(self.mapper_feed_graph_material_user_vec_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"
        str_content += '\nbes-bs-assistq\t'
        str_content += json.dumps(self.mapper_eed_bes_bs_assistq_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\ncuid2unit\t'
        str_content += json.dumps(self.mapper_cuid2unit_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nuser-center-query-entity\t'
        str_content += json.dumps(self.mapper_UserIntentionQuery_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nquery2entity\t'
        str_content += json.dumps(self.mapper_UserIntentionQuery2Entity_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\ncuid2ideaid\t'
        str_content += json.dumps(self.mapper_cuid2ideaid_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nshantou-paadrest-cdc\t'
        str_content += json.dumps(self.mapper_shantou_adrest_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nshantou-storeadrest-cdc\t'
        str_content += json.dumps(self.mapper_store_adrest_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nfeed-id-mapping\t'
        str_content += json.dumps(self.mapper_RoiqFeaIdMapping_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
	str_content += '\nfeedv2hmaterial\t'
        str_content += json.dumps(self.mapper_feedv2hmaterial_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nagile-feedback-control\t'
        str_content += json.dumps(self.mapper_AgileFeedbackControl_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nboost-pv\t'
        str_content += json.dumps(self.mapper_BoostPv_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nacg_credit_score\t'
        str_content += json.dumps(self.mapper_AcgCreditScore_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nshantou-paadrest-cdc-new\t'
        str_content += json.dumps(self.mapper_shantou_adrest_new_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        str_content += '\nnovel-webp-video\t'
        str_content += json.dumps(self.mapper_novel_webp_video_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        

        str_content += '\ncuid-sequential-event\t'
        str_content += json.dumps(self.mapper_CuidSequentialEvent_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nstyle-optimization-ctrq\t'
        str_content += json.dumps(self.mapper_style_optimization_ctrq_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nbes-cache-aware-xbox\t'
        str_content += json.dumps(self.mapper_bes_cache_aware_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nbes-comp-level-aware-xbox\t'
        str_content += json.dumps(self.mapper_bes_comp_level_aware_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nbes-winq-aware-xbox\t'
        str_content += json.dumps(self.mapper_bes_winq_aware_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nbes-winq-aware-adx-xbox\t'
        str_content += json.dumps(self.mapper_bes_winq_aware_adx_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nbes-shop-xbox\t'
        str_content += json.dumps(self.mapper_bes_shop_xbox_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')

        str_content += '\nad-devid-matched-term\t'
        str_content += json.dumps(self.mapper_AdDevIdMatchedTerm_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\ngame-crowd\t'
        str_content += json.dumps(self.mapper_GameCrowd_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nassistq_union_model\t'
        str_content += json.dumps(self.mapper_AssistUnionModelQ_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nassist_attention\t'
        str_content += json.dumps(self.mapper_assist_attention_list, \
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\npa-pdsq-pdr-update\t'
        str_content += json.dumps(self.mapper_feed_e_commerce_deepcfq_user_vec_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-lp-sdktime-profile\t'
        str_content += json.dumps(self.mapper_xbox_bes_lp_sdktime_profile_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-cuidbook\t'
        str_content += json.dumps(self.mapper_xbox_bes_cuidbook_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-at-cuidbook\t'
        str_content += json.dumps(self.mapper_xbox_bes_at_cuidbook_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-ad-entity\t'
        str_content += json.dumps(self.mapper_xbox_bes_ad_entity_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        

        str_content += '\nbes-user-action\t'
        str_content += json.dumps(self.mapper_xbox_bes_user_action_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        

        str_content += "\n"

        str_content += '\nbes-user-action-exp\t'
        str_content += json.dumps(self.mapper_xbox_bes_user_action_exp_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-long-gs\t'
        str_content += json.dumps(self.mapper_xbox_bes_long_gs_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')        
        str_content += "\n"

        str_content += '\nbes-recall-model-vector\t'
        str_content += json.dumps(self.mapper_bes_recall_u2i_small_model_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nbes-yifang-crowdid\t'
        str_content += json.dumps(self.mapper_yifang_crowdid_list_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"        
        
        str_content += '\nbes-effectvie-inter-device-whitelist\t'
        str_content += json.dumps(self.mapper_effectvie_inter_device_white_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        str_content += '\nbes-aigc-title\t'
        str_content += json.dumps(self.mapper_bes_aigc_title_list,
                ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        return str_content

    def saveToFile(self, filename):
        lastTime  = os.path.getmtime(filename)
        try:
            savefile = file(filename + '.bak', "w")
        except:
            raise FeedAsModuleError, filename + "保存文件不存在"
        savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(filename+".bak", (lastTime+1, lastTime+1))
        os.system("mv "+filename+".bak "+filename)
        return True

    def setShantouAdrest_MapperData(self, num, dictlist):
        """
        设置闪投adrest xbox mock data
        """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError(err_str)
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_shantou_adrest_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_shantou_adrest_list['mapper_result'].append(dictlist[idx])
        return True

    def setShantouAdrestNew_MapperData(self, num, dictlist):
        """
        设置闪投adrest new xbox mock data
        """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError(err_str)
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_shantou_adrest_new_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_shantou_adrest_new_list['mapper_result'].append(dictlist[idx])
        return True

    def setStoreAdrest_MapperData(self, num, dictlist):
        """
        设置门店adrest xbox mock data
        """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError(err_str)
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_store_adrest_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_store_adrest_list['mapper_result'].append(dictlist[idx])
        return True

    def setIntentModelPassport_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_intent_model_passport_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_intent_model_passport_list['mapper_result'].append(dictlist[idx])
        return True

    def setPvrDict545_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_pvr_dict_545_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_pvr_dict_545_list['mapper_result'].append(dictlist[idx])
        return True

    def setQueryPackage_MapperData(self, num, dictlist):
        """ query package """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_query_package_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_query_package_list['mapper_result'].append(dictlist[idx])
        return True

    def setDeep_IntentqUser_MapperData(self, num, dictlist):
        """ deep intentq user """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_deep_intentq_user_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_deep_intentq_user_list['mapper_result'].append(dictlist[idx])
        return True

    def setDeep_IntentqQuery_MapperData(self, num_query, dictlist_query, num_user, dictlist_user):
        """ deep intentq query """
        #num参数合法性检查
        #if (num_query <= 0) or (num_query > 0 and len(dictlist_query) != num_query):
        #    err_str=str(num_query) +  "dictlist_query num_query 参数不正确" + str(len(dictlist_query))
        #    raise FeedAsModuleError
        #    raise FeedAsModuleError("dictlist num 参数不正确")
        #if (num_user < 0) or (num_user > 0 and len(dictlist_user) != num_user):
        #    err_str=str(num_user) +  "dictlist_user num_user 参数不正确" + str(len(dictlist_user))
        #    raise FeedAsModuleError
        #    raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist_query)):
            for key in dictlist_query[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_deep_intentq_query_list = {"status":"0", "mapper_result":[]}
        for idx in range(num_query):
            if len(dictlist_query[idx]) != 0:
                self.mapper_deep_intentq_query_list['mapper_result'].append(dictlist_query[idx])

        for i in range(len(dictlist_user)):
            for key in dictlist_user[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_deep_intentq_user_list = {"status":"0", "mapper_result":[]}
        for idx in range(num_user):
            if len(dictlist_user[idx]) != 0:
                self.mapper_deep_intentq_user_list['mapper_result'].append(dictlist_user[idx])
        return True

    def setOtpaPackage_MapperData(self, num, dictlist):
        """ otpa package """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_otpa_package_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_otpa_package_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedbesXbox_MapperData(self, num, dictlist):
        """ feedbes xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feedbes_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feedbes_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setAudienceRetargetPackage_MapperData(self, num, dictlist):
        """ audience retarget package """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_audience_retarget_package_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_audience_retarget_package_list['mapper_result'].append(dictlist[idx])
        return True

    def setVideoFeature_MapperData(self, num, dictlist):
        """ video feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_video_feature_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_video_feature_list['mapper_result'].append(dictlist[idx])
        return True

    def setVideoAdSemVec_MapperData(self, num, dictlist):
        """ video feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_video_ad_sem_vec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_video_ad_sem_vec_list['mapper_result'].append(dictlist[idx])
        return True

    def setLongTermFea_MapperData(self, num, dictlist):
        """ video feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_long_term_fea_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_long_term_fea_list['mapper_result'].append(dictlist[idx])
        return True

    def setHaokanLongTermFea_MapperData(self, num, dictlist):
        """ video feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_haokan_long_term_fea_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_haokan_long_term_fea_list['mapper_result'].append(dictlist[idx])
        return True

    def setIdeaHistoricalInfo(self, num, dictlist):
        """ idea historical info  """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_idea_historical_info = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_idea_historical_info['mapper_result'].append(dictlist[idx])
        return True

    def setIdeaidMaterial_MapperData(self, num, dictlist):
        """ ideaid material fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ideaid_material_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ideaid_material_list['mapper_result'].append(dictlist[idx])
        return True

    def setPositionqUserInfo_MapperData(self, num, dictlist):
        """ xbox_positionq_info fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_positionq_info_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_positionq_info_list['mapper_result'].append(dictlist[idx])
        return True

    def setGameInterestQueryDict_MapperData(self, num, dictlist):
        """game_interest_query_dict"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_game_interest_query_dict_info_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_game_interest_query_dict_info_list['mapper_result'].append(dictlist[idx])
        return True

    def setQuitSupportCuidDict_MapperData(self, num, dictlist):
        """quit_support_cuid_dict"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_quit_support_cuid_whitelist_info_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_quit_support_cuid_whitelist_info_list['mapper_result'].append(dictlist[idx])
        return True


    def setNovelScene_MapperData(self, num, dictlist):
        """ xbox_novel_scene fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_novel_scene_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_novel_scene_list['mapper_result'].append(dictlist[idx])
        return True

    def setPcWindowTrans_MapperData(self, num, dictlist):
        """ xbox_pc_window_trans fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_pc_window_trans_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_pc_window_trans_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesAttention_MapperData(self, num, dictlist):
        """ xbox_bes_user2attention """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_user2attention_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_user2attention_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesClkConvProfile_MapperData(self, num, dictlist):
        """ xbox_bes_clk_conv_profile """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_clk_conv_profile_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_clk_conv_profile_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesMtjProfile_MapperData(self, num, dictlist):
        """ xbox_bes_mtj_profile """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_mtj_profile_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_mtj_profile_list['mapper_result'].append(dictlist[idx])

    def setBesInterestedTerm_MapperData(self, num, dictlist):
        """ xbox_bes_interested_term """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_interested_term_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_interested_term_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesTradeGameProfile_MapperData(self, num, dictlist):
        """ xbox_bes_trade_game_profile """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_trade_game_profile_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_trade_game_profile_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesMtTransformMaterial_MapperData(self, num, dictlist):
        """ bes_mt_transform material fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_mt_transform_material_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_mt_transform_material_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setOpenscreenMtTransformMaterial_MapperData(self, num, dictlist):
        """ openscreen_mt_transform material fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_openscreen_mt_transform_material_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_openscreen_mt_transform_material_list['mapper_result'].append(dictlist[idx])
        return True

    def setMaterialContent_MapperData(self, num, dictlist):
        """ material fea """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_material_content_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_material_content_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedMtTrans_MapperData(self, num, dictlist):
        """ feed mt trans """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feed_mt_trans_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_mt_trans_list['mapper_result'].append(dictlist[idx])
        return True

    def setHaokanInterestFeature_MapperData(self, num, dictlist):
        """ haokan interest feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_haokan_interest_feature_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_haokan_interest_feature_list['mapper_result'].append(dictlist[idx])
        return True

    def setNewHaokanInterestFeature_MapperData(self, num, dictlist):
        """ New Haokan interest feature """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_new_haokan_interest_feature_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_new_haokan_interest_feature_list['mapper_result'].append(dictlist[idx])
        return True

    def setIntentXbox_MapperData(self, num, dictlist):
        """ query intent """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_query_intent_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_query_intent_list['mapper_result'].append(dictlist[idx])
        return True


    def setIntentModelCuid_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_intent_model_cuid_list = {"status":0,"mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_intent_model_cuid_list['mapper_result'].append(dictlist[idx])
        return True

    def setIntentModel_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_intent_model_list = {"status":0,"mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_intent_model_list['mapper_result'].append(dictlist[idx])
        return True

    def setPassportQuery_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_passport_query_list = {"status":0,"mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_passport_query_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedTitleContext_MapperData(self, num, dictlist):
        """ set title context query"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError, err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_feed_title_context = {"status": 0, "mapper_result": []}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_title_context['mapper_result'].append(dictlist[idx])
        return True

    def setSeq2query_MapperData(self, num, dictlist):
        """ set seq2 query """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError(err_str)
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_seq_query_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_seq_query_list['mapper_result'].append(dictlist[idx])
        return True

    def setUser2query_MapperData(self, num, dictlist):
        """ set seq2 query """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError(err_str)
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_query_list = {"status":0, "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_query_list['mapper_result'].append(dictlist[idx])
        return True


    def setIntentModelMulti_MapperData(self,num,dictlist):
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num) :
            err_str=str(num) +  "dictlist num 参数不正确" +str(len(dictlist))
            raise FeedAsModuleError,err_str
            raise FeedAsModuleError, "dictlist num 参数不正确"
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError, key + "不在字典中"
        self.mapper_intent_model_multi_list = {"status":0,"mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_intent_model_multi_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedCPMServer_MapperData(self, num, dictlist):
        """ feed cpm server """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feed_cpm_server_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_cpm_server_list['mapper_result'].append(dictlist[idx])
        return True

    def setXboxUserLdaAdVector_MapperData(self, num, dictlist):
        """ xbox user lda ad vector """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_lda_ad_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_lda_ad_list['mapper_result'].append(dictlist[idx])
        return True

    def setXboxUserLdaNewsVector_MapperData(self, num, dictlist):
        """ xbox user lda news vector """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_lda_news_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_lda_news_list['mapper_result'].append(dictlist[idx])
        return True

    def setCookieBrandCtrq_MapperData(self, num, dictlist):
        """ xbox cookie brand ctrq """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CookieBrandCtrqRatio_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CookieBrandCtrqRatio_list['mapper_result'].append(dictlist[idx])
        return True

    def setAndersenFeedImage_MapperData(self, num, dictlist):
        """ AndersenFeedImage """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AndersenFeedImage_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AndersenFeedImage_list['mapper_result'].append(dictlist[idx])
        return True


    def setCuidChurnRatio_MapperData(self, num, dictlist):
        """ xbox cuid churn ratio """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CuidChurnRatio_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CuidChurnRatio_list['mapper_result'].append(dictlist[idx])
        return True

    def setTitle2Vec_MapperData(self, num, dictlist):
        """ xbox User Richq ratio """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_Title2Vec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_Title2Vec_list['mapper_result'].append(dictlist[idx])
        return True

    def setCuid2Refresh_MapperData(self, num, dictlist):
        """ xbox User Richq ratio """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_Cuid2Refresh_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_Cuid2Refresh_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserRichqRatio_MapperData(self, num, dictlist):
        """ xbox User Richq ratio """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserRichqRatio_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserRichqRatio_list['mapper_result'].append(dictlist[idx])
        return True

    def setCuidTimeOnline_MapperData(self, num, dictlist):
        """ xbox cuid time online """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CuidTimeOnline_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CuidTimeOnline_list['mapper_result'].append(dictlist[idx])
        return True

    def setHistoryClickedAdSimilarity_MapperData(self, num, dictlist):
        """ xbox history_click_ad_similarity sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_HistoryClickedAdSimilarity_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_HistoryClickedAdSimilarity_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserLevel_MapperData(self, num, dictlist):
        """ xbox person level"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserLevel_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserLevel_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedAdvSign_MapperData(self, num, dictlist):
        """ xbox adv sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_FeedAdvSign_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_FeedAdvSign_list['mapper_result'].append(dictlist[idx])
        return True

    def setXboxFreqControl_MapperData(self, num, dictlist):
        """ xbox freq control """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_XboxFreqControl_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_XboxFreqControl_list['mapper_result'].append(dictlist[idx])
        return True

    def setAsyncReqNext_MapperData(self, num, dictlist):
        """ async req next """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AsyncReqNext_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AsyncReqNext_list['mapper_result'].append(dictlist[idx])
        return True

    def setXboxBrandFreqControl_MapperData(self, num, dictlist):
        """ xbox brand freq control """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_XboxBrandFreqControl_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_XboxBrandFreqControl_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserModelAttention_MapperData(self, num, dictlist):
        """ xbox user model attention """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_model_attention_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_model_attention_list['mapper_result'].append(dictlist[idx])
        return True

    def setCookieTrade2Ctrq_MapperData(self, num, dictlist):
        """ xbox cookie trade2 ctrq """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CookieTrade2CtrqRatio_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CookieTrade2CtrqRatio_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserAdsVector_MapperData(self, num, dictlist):
        """ xbox user lp vector """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserAdsVector_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserAdsVector_list['mapper_result'].append(dictlist[idx])
        return True

    def setAodUserReplaceword_MapperData(self, num, dictlist):
        """ set aod user replaceword """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_aod_user_replaceword_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_aod_user_replaceword_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserPreferenceCtrl_MapperData(self, num, dictlist):
        """ set user preference control """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserPreferenceCtrl_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserPreferenceCtrl_list['mapper_result'].append(dictlist[idx])
        return True


    def setImageqCos_MapperData(self, num, dictlist):
        """ set imageq ad vector cos """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ImageqCos_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ImageqCos_list['mapper_result'].append(dictlist[idx])
        return True

    def setImageqQualityCos_MapperData(self, num, dictlist):
        """ set imageq quality ad vector cos """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ImageqQualityCos_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ImageqQualityCos_list['mapper_result'].append(dictlist[idx])
        return True

    def setMtqMvqInnerProc_MapperData(self, num, dictlist):
        """ set mtq mvq ad vector innerproc """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_MtqMvqInnerProc_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_MtqMvqInnerProc_list['mapper_result'].append(dictlist[idx])
        return True

    def setMtqMvqInnerProcQua_MapperData(self, num, dictlist):
        """ set mtq mvq ad vector innerproc """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_MtqMvqInnerProcQua_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_MtqMvqInnerProcQua_list['mapper_result'].append(dictlist[idx])
        return True

    def setAdVectorCos_MapperData(self, num, dictlist):
        """ set titleq ad vector cos """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AdVectorCos_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AdVectorCos_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedDynamicAds_MapperData(self, num, dictlist):
        """ set FeedDynamicAds xbox dict data"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_FeedDynamicAds_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_FeedDynamicAds_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedDynamicImage_MapperData(self, num, dictlist):
        """ set FeedDynamicImage xbox dict data"""
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_FeedDynamicImage_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_FeedDynamicImage_list['mapper_result'].append(dictlist[idx])
        return True

    def setPcEeMtNew_MapperData(self, num, dictlist):
        """ PcEeMtNew """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_PcEeMtNew_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_PcEeMtNew_list['mapper_result'].append(dictlist[idx])
        return True

    def setArchMaster_MapperData(self, num, dictlist):
        """ ArchMaster """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ArchMaster_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ArchMaster_list['mapper_result'].append(dictlist[idx])
        return True

    def setUIDEmbed_MapperData(self, num, dictlist):
        """ xbox liveroom sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UIDEmbed_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UIDEmbed_list['mapper_result'].append(dictlist[idx])
        return True
 
    def setUIDEmbedShort_MapperData(self, num, dictlist):
        """ xbox liveroom sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UIDEmbedShort_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UIDEmbedShort_list['mapper_result'].append(dictlist[idx])
        return True
 
    def setLiveRoom_MapperData(self, num, dictlist):
        """ xbox liveroom sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_LiveRoom_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_LiveRoom_list['mapper_result'].append(dictlist[idx])
        return True

    def setDxdOrderOpt_MapperData(self, num, dictlist):
        """ xbox dxd_order_opt sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_DxdOrderOpt_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_DxdOrderOpt_list['mapper_result'].append(dictlist[idx])
        return True

    def setVideoqMmdict_MapperData(self, num, dictlist):
        """ xbox videoq-mmdict sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_videoqmmdict_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_videoqmmdict_list['mapper_result'].append(dictlist[idx])
        return True

    def setVideoqProfile_MapperData(self, num, dictlist):
        """ xbox videoq-profile sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_videoqprofile_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_videoqprofile_list['mapper_result'].append(dictlist[idx])
        return True

    def setUeThreshold_MapperData(self, num, dictlist):
        """ xbox ue-threshold sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_uethreshold_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_uethreshold_list['mapper_result'].append(dictlist[idx])
        return True

    def setEplayIdeaid30days_MapperData(self, num, dictlist):
        """ xbox EplayIdeaid30days sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_eplayideaid30days_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_eplayideaid30days_list['mapper_result'].append(dictlist[idx])
        return True

    def setVideoIdeaidQuantMmdict_MapperData(self, num, dictlist):
        """ xbox VideoIdeaidQuantMmdict sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_videoideaidquantmmdict_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_videoideaidquantmmdict_list['mapper_result'].append(dictlist[idx])
        return True

    def setImageInfoFea_MapperData(self, num, dictlist):
        """ xbox feed-image-fea sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ImageInfoFea_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ImageInfoFea_list['mapper_result'].append(dictlist[idx])
        return True

    def setAdvAttention_MapperData(self, num, dictlist):
        """ xbox adv_attention sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AdvAttention_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AdvAttention_list['mapper_result'].append(dictlist[idx])
        return True

    def setAdcpmFeaInfo_MapperData(self, num, dictlist):
        """ set adcpm fea w """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_adcpm_fea_w_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_adcpm_fea_w_list['mapper_result'].append(dictlist[idx])
        return True

    def setAdClkSeq_MapperData(self, num, dictlist):
        """ set ad clk seq """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_ad_clk_seq_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_ad_clk_seq_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesSdkApplist_MapperData(self, num, dictlist):
        """ set adv vector data """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_BesSdkApplist_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_BesSdkApplist_list['mapper_result'].append(dictlist[idx])
        return True

    def setCuidPostCtrGroup_MapperData(self, num, dictlist):
        """set cuid"""
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CuidPostCtrGroup_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CuidPostCtrGroup_list['mapper_result'].append(dictlist[idx])
        return True

    def setOcpcGameFavorCuidlist_MapperData(self, num, dictlist):
        """ set ocpc game favor cuid """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_OcpcGameFavorCuid_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_OcpcGameFavorCuid_list['mapper_result'].append(dictlist[idx])
        return True

    def setTiebaBrandWeight_MapperData(self, num, dictlist):
        """ xbox tieba brand weight """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_TiebaBrandWeight_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_TiebaBrandWeight_list['mapper_result'].append(dictlist[idx])
        return True

    def setTiebaCuidIgnoreAds_MapperData(self, num, dictlist):
        """ xbox tieba cuid ignore ad """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_TiebaCuidIgnoreAds_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_TiebaCuidIgnoreAds_list['mapper_result'].append(dictlist[idx])
        return True

    def setNovelDynamicInterval_MapperData(self, num, dictlist):
        """ xbox novel dynamic interval """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_NovelDynamicInterval_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_NovelDynamicInterval_list['mapper_result'].append(dictlist[idx])
        return True

    def setHaokanCuidTag_MapperData(self, num, dictlist):
        """ xbox haokan cuid tag """
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_HaokanCuidTag_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_HaokanCuidTag_list['mapper_result'].append(dictlist[idx])
        return True

    def setAttentionConv_MapperData(self, num, dictlist):
        """ attention to conv """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_attention_conv_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_attention_conv_list['mapper_result'].append(dictlist[idx])
        return True

    def setItemToItem_MapperData(self, num, dictlist):
        """ attention to conv """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_cuid2unit_list = {"status":"0", "mapper_result":[]}
        self.mapper_cuid2ideaid_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_cuid2unit_list['mapper_result'].append(dictlist[idx])
                self.mapper_cuid2ideaid_list = {"status":"0", "mapper_result":[]}
        return True

    def setBesInterestTransToAs_MapperData(self, num, dictlist):
        """ setBesInterestTransToAs_MapperData """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_interest_trans_to_as_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_interest_trans_to_as_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesUserGraph_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_user_graph_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_user_graph_list['mapper_result'].append(dictlist[idx])
        return True

    def setCliqueGraphUservec_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_clique_graph_uservec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_clique_graph_uservec_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setUserUnderstandSignal_MapperData(self, num, dictlist):
        """ bes_new_device """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_new_device_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_new_device_list['mapper_result'].append(dictlist[idx])
        return True

    def setActiveBlacklist_MapperData(self, num, dictlist):
        """ active blacklist """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_active_blacklist_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_active_blacklist_list['mapper_result'].append(dictlist[idx])
        return True

    def setEshowFreqControlCrowds_MapperData(self, num, dictlist):
        """ eshow freq control crowds """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_eshow_freq_control_crowds_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_eshow_freq_control_crowds_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesIaaFreqCrowd_MapperData(self, num, dictlist):
        """ bes iaa freq crowd """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_iaa_freq_crowd_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_iaa_freq_crowd_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setUserHistoryClick_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_history_click_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_history_click_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setUserHistoryClickEntity_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_history_click_entity_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_history_click_entity_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setShoubaiCacheBw_MapperData(self, num, dictlist):
        """ xbox shoubai cache bw """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_user_history_click_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_user_history_click_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setFeedBesBsAssistq_MapperData(self, num, dictlist):
        """ xbox bes-bs-assistq """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_eed_bes_bs_assistq_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_eed_bes_bs_assistq_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setFeedGraphUserVec_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feed_graph_user_vec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_graph_user_vec_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedGraphMaterialUserVec_MapperData(self, num, dictlist):
        """ xbox user graph """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feed_graph_material_user_vec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_graph_material_user_vec_list['mapper_result'].append(dictlist[idx])
        return True


    def setUserIntentionQuery_MapperData(self, num, dictlist):
        """ UserIntention """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserIntentionQuery_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserIntentionQuery_list['mapper_result'].append(dictlist[idx])
        return True

    def setUserIntentionQuery2Entity_MapperData(self, num, dictlist):
        """ UserIntention """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_UserIntentionQuery2Entity_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_UserIntentionQuery2Entity_list['mapper_result'].append(dictlist[idx])
        return True

    def set_RoiqFeaIdMapping_MapperData(self, num, dictlist):
        """ RoiqFeaIdMapping """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_RoiqFeaIdMapping_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_RoiqFeaIdMapping_list['mapper_result'].append(dictlist[idx])
        return True
	
    def setFeedV2hMaterial_MapperData(self, num, dictlist):
        """ xbox User Richq ratio """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feedv2hmaterial_list= {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feedv2hmaterial_list['mapper_result'].append(dictlist[idx])
        return True

    def setAgileFeedbackControl_MapperData(self, num, dictlist):
        """ AgileFeedbackControl """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AgileFeedbackControl_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AgileFeedbackControl_list['mapper_result'].append(dictlist[idx])
        return True

    def setBoostPv_MapperData(self, num, dictlist):
        """ BoostPv """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_BoostPv_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_BoostPv_list['mapper_result'].append(dictlist[idx])
        return True

    def setAcgCreditScore_MapperData(self, num, dictlist):
        """ BoostPv """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AcgCreditScore_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AcgCreditScore_list['mapper_result'].append(dictlist[idx])
        return True

    def setCuidSequentialEvent_MapperData(self, num, dictlist):
        """ xbox cuid_sequential_event sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_CuidSequentialEvent_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_CuidSequentialEvent_list['mapper_result'].append(dictlist[idx])
        return True

    def setAdDevIdMatchedTerm_MapperData(self, num, dictlist):
        """ xbox ad_devid_matched_term sign """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AdDevIdMatchedTerm_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AdDevIdMatchedTerm_list['mapper_result'].append(dictlist[idx])
        return True
    
    def setNovelWebpVideo_MapperData(self, num, dictlist):
        """ novel_webp_video """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_novel_webp_video_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_novel_webp_video_list['mapper_result'].append(dictlist[idx])
        return True

    def setStyleOptimizaitonCtrq_MapperData(self, num, dictlist):
        """ style_optimization_ctrq """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_style_optimization_ctrq_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_style_optimization_ctrq_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesCacheAwareXbox_MapperData(self, num, dictlist):
        """ bes_cache_aware_xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_cache_aware_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_cache_aware_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesCompLevelAwareXbox_MapperData(self, num, dictlist):
        """ bes_comp_level_aware_xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_comp_level_aware_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_comp_level_aware_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesWinqAwareXbox_MapperData(self, num, dictlist):
        """ bes_winq_aware_xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_winq_aware_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_winq_aware_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesWinqAwareAdxXbox_MapperData(self, num, dictlist):
        """ bes_winq_aware_adx_xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_winq_aware_adx_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_winq_aware_adx_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesShopXbox_MapperData(self, num, dictlist):
        """ bes_shop_xbox """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_shop_xbox_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_shop_xbox_list['mapper_result'].append(dictlist[idx])
        return True

    def setGameCrowd_MapperData(self, num, dictlist):
        """ game_crowd """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_GameCrowd_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_GameCrowd_list['mapper_result'].append(dictlist[idx])
        return True

    def setAssistUnionModelQ_MapperData(self, num, dictlist):
        """ game_crowd """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_AssistUnionModelQ_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_AssistUnionModelQ_list['mapper_result'].append(dictlist[idx])
        return True

    def setAssistAttention_MapperData(self, num, dictlist):
        """ xbox assist attention """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_assist_attention_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_assist_attention_list['mapper_result'].append(dictlist[idx])
        return True

    def setFeedECommerceDeepcfqUserVec_MapperData(self, num, dictlist):
        """ xbox user ecommerce deepcfq """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) + "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_feed_e_commerce_deepcfq_user_vec_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_feed_e_commerce_deepcfq_user_vec_list['mapper_result'].append(dictlist[idx])
        return True

    def setBesLpSdkTimeProfile_MapperData(self, num, dictlist):
        """ BesLpSdkTimeProfile """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_lp_sdktime_profile_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_lp_sdktime_profile_list['mapper_result'].append(dictlist[idx])

    def setBesCuidbook_MapperData(self, num, dictlist):
        """ setBesCuidbook """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_cuidbook_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_cuidbook_list['mapper_result'].append(dictlist[idx])

    def setBesAtCuidbook_MapperData(self, num, dictlist):
        """ setBesAtCuidbook """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_at_cuidbook_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_at_cuidbook_list['mapper_result'].append(dictlist[idx])

    def setBesUserAction_MapperData(self, num, dictlist):
        """ setBesUserAction """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_user_action_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_user_action_list['mapper_result'].append(dictlist[idx])

    def setBesUserActionExp_MapperData(self, num, dictlist):
        """ setBesUserAction """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_user_action_exp_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_user_action_exp_list['mapper_result'].append(dictlist[idx])

    def setBesLongGs_MapperData(self, num, dictlist):
        """ setBesUserLongGs """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_long_gs_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_long_gs_list['mapper_result'].append(dictlist[idx])


    def setBesAdEntity_MapperData(self, num, dictlist):
        """ BesAdEntity """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_xbox_bes_ad_entity_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_xbox_bes_ad_entity_list['mapper_result'].append(dictlist[idx])

    def setBesRecallModelVector_MapperData(self, num, dictlist):
        """ BesRecallModelVector """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_recall_u2i_small_model_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_recall_u2i_small_model_list['mapper_result'].append(dictlist[idx])

    def setYifangCrowdDeviceid_MapperData(self, num, dictlist):
        """ BesRecallModelVector """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_yifang_crowdid_list_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_yifang_crowdid_list_list['mapper_result'].append(dictlist[idx])

    def setBesEfiDeviceWhiteList_MapperData(self, num, dictlist):
        """ BesEfiDeviceWhiteList """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_effectvie_inter_device_white_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_effectvie_inter_device_white_list['mapper_result'].append(dictlist[idx])

    def setBesAigcTitle_MapperData(self, num, dictlist):
        """ BesAigcTitle """
        #num参数合法性检查
        if (num <= 0) or (num > 0 and len(dictlist) != num):
            err_str=str(num) +  "dictlist num 参数不正确" + str(len(dictlist))
            raise FeedAsModuleError
            raise FeedAsModuleError("dictlist num 参数不正确")
        #feature字段名称合法性检查
        for i in range(len(dictlist)):
            for key in dictlist[i].keys():
                if key not in self.mapper_name_list:
                    raise FeedAsModuleError(key + "不在字典中")
        self.mapper_bes_aigc_title_list = {"status":"0", "mapper_result":[]}
        for idx in range(num):
            if len(dictlist[idx]) != 0:
                self.mapper_bes_aigc_title_list['mapper_result'].append(dictlist[idx])

class XboxStub(ServerComponent):
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
    #def __init__(self, env_path, name, path="", env_num=0):
        ServerComponent.__init__(self)
        self.env_path = env_path
        self.name = name
        self.path = path
        self.host_info={}
        self.env_num = env_num
        if self.path == "":
            self.path = self.env_path + "/feedas/xbm_pb_stub/"
        self.conf_xboxstub = UlConf(self,'xbm_pb_stub.conf',path=self.path+"/conf/xbm_pb_stub.conf",env_num = self.env_num)
        #self.conf_xboxstub = ImUbconf(self,self.path+"/conf/xbm_pb_stub.conf")
        self.xboxstubdata = FeedAsXboxStubData()
        self.xboxstubdata_path = self.path + "/xbm.info"
        self.xboxstubdata.saveToFile(self.xboxstubdata_path)
        self.arguments = "-d >/dev/null 2>&1"

    def setMapper(self,dictlist):
        self.xboxstubdata.loadFromObj(dictlist)
        self.xboxstubdata.saveToFile(self.xboxstubdata_path)

    def setListenPort(self,port):
        self.ListenPort = port
        self.conf_xboxstub.setValue("LISTEN_PORT", str(self.ListenPort))

    def getListenPort(self):
        if self.ListenPort == 0:
            self.ListenPort = self.conf_xboxstub.getValue("LISTEN_PORT")
        return self.ListenPort

    #def setconnection(self,port):
    #    lenth = len(self.conf['xbc']["Dicts"]['Dict'])
    #    for i in range(lenth):
    #        self.conf['xbc']["Dicts"]['Dict'][i]['IPPort'][0] = "127.0.0.1" +":"+str(port)
    #        self.conf['xbc'].dump()

    def getPort(self):
        return self.port

    def recover(self):
        #self.mapperstubdata.setMapperData(1,self.pos_base,neg_base)
        pass

if __name__ == "__main__":
    mapper_data = FeedAsMapperStubData()
    mapper_stub = Mapperstub("/home/chenwenjuan/myworkspace/app/ecom/im/imas/mixer_cts/run_env/mixer", "xbm_pb_stub", "/home/chenwenjuan/myworkspace/app/ecom/im/imas/mixer_cts/run_env/mixer/xbm_pb_stub")
    pos_score_dict=[{"status":"1", "result_status":"1","result":"0.3"},{"status":"1", "result_status":"1","result":"0.8"}]
    neg_score_dict=[{"status":"1", "result_status":"1","result":"0.0"},{"status":"1", "result_status":"1","result":"0.8"}]
    mapper_data.setMapperData(2,pos_score_dict,neg_score_dict)
    mapper_stub.setMapper(mapper_data)
    #mapper_data.saveToFile('./test.cwj')
    print "set mapdata success"
