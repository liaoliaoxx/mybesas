# -*- coding:gbk -*-
"""
@author: bianfeifei
@copyright: Baidu Inc
@date: 2018.12.02
"""
import os
import time
import json
import copy

from control.globals import Global
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import ServerComponent

class NewPredictorStubData(object):
    """
    new predictor stub data
    """
    results = []
    results_base = []
    def __init__(self):
        self.intentqData = {"results":[], "error_no":0}
        self.intentxqData = {"results":[], "error_no":0}
        self.epvqData = {"results":[], "error_no":0}
        self.feedxqData = {"results":[], "error_no":0}
        self.wnsepvqData = {"results":[], "error_no":0}
        self.feedctrqData = {"results":[], "error_no":0}
        self.wtiebaqData = {"results":[], "error_no":0}
        self.roiqData = {"results":[], "error_no":0}
        self.feedroiq_sortData = {"results":[], "error_no":0}
        self.unified_feedroiq_formData = {"results":[], "error_no":0}
        self.unified_feedroiq_activateData = {"results":[], "error_no":0}
        self.unified_feedroiq_form2Data = {"results":[], "error_no":0}
        self.unified_feedroiq_activate2Data = {"results":[], "error_no":0}
        self.unified_feedroiq_creditData = {"results":[], "error_no":0}
        self.unified_feedroiq_livevideoData = {"results":[], "error_no":0}
        self.unified_feedroiq_livevideoDeepData = {"results":[], "error_no":0}
        self.unified_feedroiq_livevideoProdData = {"results":[], "error_no":0}
        self.unified_feedroiq_turnupData = {"results":[], "error_no":0}
        self.unified_feedroiq_store_linkData = {"results":[], "error_no":0}
        self.unified_feedroiq_dxdData = {"results":[], "error_no":0}
        self.unified_feedroiq_assistData = {"results":[], "error_no":0}
        self.unified_feedroiq_gradeData = {"results":[], "error_no":0}
        self.unified_feedroiq_ltvData = {"results":[], "error_no":0}
        self.unified_feedroiq_novelData = {"results":[], "error_no":0}
        self.feedpayroiq_wx_gameData = {"results":[], "error_no":0}
        self.feedroiq_dnn_formData = {"results":[], "error_no":0}
        self.feedroiq_dnn_activateData = {"results":[], "error_no":0}
        self.feedroiq_dnn_ecommerceData = {"results":[], "error_no":0}
        self.feedroiq_dnn_paytypeData = {"results":[], "error_no":0}
        self.feedroiq_mod_unitid_expData = {"results":[], "error_no":0}
        self.feed_e2eqData = {"results":[], "error_no":0}
        self.feedroiq_generalData = {"results":[], "error_no":0}
        self.feedroiq_formData = {"results":[], "error_no":0}
        self.feedroiq_activateData = {"results":[], "error_no":0}
        self.feedbes_roiqData = {"results":[], "error_no":0}
        self.feedbesroihqData = {"results":[], "error_no":0}
        self.feedbesroihqData0 = {"results":[], "error_no":0}
        self.feedbesroihqData1 = {"results":[], "error_no":0}
        self.feedbesroihqData2 = {"results":[], "error_no":0}
        self.feedbesroihqData3 = {"results":[], "error_no":0}
        self.feedbesroihq_coldboostData = {"results":[], "error_no":0}
        self.ocpmroiqData = {"results":[], "error_no":0}
        self.ocpmasqData = {"results":[], "error_no":0}
        self.clkqData = {"results":[], "error_no":0}
        self.dislikeqData = {"results":[], "error_no":0}
        self.positionqData = {"results":[], "error_no":0}
        self.positionqUeData = {"results":[], "error_no":0}
        self.positionqEshowData = {"results":[], "error_no":0}
        self.usqData = {"results":[], "error_no":0}
        self.labelmodel_convertData = {"results":[], "error_no":0}
        self.labelmodel_delayData = {"results":[], "error_no":0}
        self.wconvqData = {"results":[], "error_no":0}
        self.feedstoreroiqData = {"results":[], "error_no": 0}
        self.videoroiqData = {"results":[], "error_no": 0}
        self.feedroiqDeepData = {"results":[], "error_no": 0}
        self.feedroiqGameData = {"results":[], "error_no": 0}
        self.asqusermodelData = {"results":[], "error_no":0}
        self.feedroiqDeepGeneralData = {"results":[], "error_no": 0}
        self.feeddislikeasnnqData = {"results":[], "error_no": 0}
        self.besDeeproiqData = {"results":[], "error_no": 0}
        self.besPayDeeproiqData = {"results":[], "error_no": 0}
        self.besRawDeeproiqData = {"results":[], "error_no": 0}
        self.besRemainDeeproiqData = {"results":[], "error_no": 0}
        self.besWinqData = {"results":[], "error_no": 0}
        self.besWinqAdxData = {"results":[], "error_no": 0}
        self.besRemarketqData = {"results":[], "error_no": 0}
        self.feednnqData = {"results":[], "error_no":0}
        self.feedasqData = {"results":[], "error_no":0}
        self.feedmixasqroiqformmodelData = {"results":[], "error_no":0}
        self.feedasqadmodelData = {"results":[], "error_no":0}
        self.feedasqadmodel2Data = {"results":[], "error_no":0}
        self.feedasqad_imgmodelData = {"results":[], "error_no":0}
        self.feedasqad_videomodelData = {"results":[], "error_no":0}
        self.videofeedasq_feedeplayqData = {"results":[], "error_no":0}
        self.only_videofeedasqData = {"results":[], "error_no":0}
        self.smallvideoasq_eplayqData = {"results":[], "error_no":0}
        self.only_smallvideoasqData = {"results":[], "error_no":0}
        self.videofeedasqData = {"results":[], "error_no":0}
        self.feeduserqData = {"results":[], "error_no":0}
        self.feeduserqxData = {"results":[], "error_no":0}
        self.feeduserqhcData = {"results":[], "error_no":0}
        self.feeduserqrewardvideoData = {"results":[], "error_no":0}
        self.rewardvideoctrqData = {"results":[], "error_no":0}
        self.rewardvideocvrqData = {"results":[], "error_no":0}
        self.rewardvideoroiqData = {"results":[], "error_no":0}
        self.feedannqData = {"results":[], "error_no":0}
        self.ocpcuserqData = {"results":[], "error_no":0}
        self.deeproiuserqData = {"results":[], "error_no":0}
        self.dislikeuserqData = {"results":[], "error_no":0}
        self.infor_titleqData = {"results":[], "error_no":0}
        self.dssmQueryData = {"results": [], "error_no": 0}
        self.examqData = {"results": [], "error_no": 0}
        self.deepcfqKnnData = {"results":[], "error_no":0}
        self.imageuserqData = {"results":[], "error_no":0}
        self.imageuserqvData = {"results":[], "error_no":0}
        self.credit_imageuserqData = {"results":[], "error_no":0}
        self.feedunifysortqData = {"results":[], "error_no":0}
        self.imageuserq_smallData = {"results":[], "error_no":0}
        self.feeddeeproiqData = {"results":[], "error_no":0}
        self.mtqeplayData = {"results":[], "error_no":0}
        self.roiuserqData = {"results":[], "error_no":0}
        self.besannqData = {"results":[], "error_no":0}
        self.videofeedannqData = {"results":[], "error_no":0}
        self.besnovelannqData = {"results":[], "error_no":0}
        self.vernovelannqData = {"results":[], "error_no":0}
        self.tiebaannqData = {"results":[], "error_no":0}
        self.tbctcvruserqData = {"results":[], "error_no":0}
        self.tbroiuserqData = {"results":[], "error_no":0}
        self.verctcvruserqData = {"results":[], "error_no":0}
        self.abacus_verctcvruserqData = {"results":[], "error_no":0}
        self.verroinnqData = {"results":[], "error_no":0}
        self.besscvrannqData = {"results":[], "error_no":0}
        self.besctcvruserqData = {"results":[], "error_no":0}
        self.besdeepcvruserqData = {"results":[], "error_no":0}
        self.feedsimqData = {"results":[], "error_no":0}
        self.feedrelqData = {"results":[], "error_no":0}
        self.feedtbqData = {"results":[], "error_no":0}
        self.gxyfeedtbappqData = {"results":[], "error_no":0}
        self.feedhcqData = {"results":[], "error_no":0}
        self.feedbesqData = {"results":[], "error_no":0}
        self.feedbeslqData = {"results":[], "error_no":0}
        self.feeddnnbesqgpuData = {"results":[], "error_no":0}
        self.feeddnnbesqData = {"results":[], "error_no":0}
        self.videofeedctrqData = {"results":[], "error_no":0}
        self.feedcloseqData = {"results":[], "error_no":0}
        self.feedinterestqData = {"results":[], "error_no":0}
        self.feedimageqData = {"results":[], "error_no":0}
        self.feedeplayqData = {"results":[], "error_no":0}
        self.feedeplayqAutoData = {"results":[], "error_no":0}
        self.feedeplayqNonautoData = {"results":[], "error_no":0}
        self.eplayconvqData = {"results":[], "error_no":0}
        self.ceplayqEplayconvqData = {"results":[], "error_no":0}
        self.verticalCeplayqEplayconvqData = {"results":[], "error_no":0}
        self.feedscvrqData = {"results":[], "error_no":0}
        self.feednnnsqData = {"results":[], "error_no":0}
        self.proqData = {"results":[], "error_no":0}
        self.preconvqData = {"results":[], "error_no":0}
        self.reachqData = {"results":[], "error_no":0}
        self.feedpayqData = {"results":[], "error_no":0}
        self.bes_assistqData = {"results":[], "error_no":0}
        self.bes_assistq1Data = {"results":[], "error_no":0}
        self.new_besassistqData = {"results":[], "error_no":0}
        self.feedcpc_pv_assistqData = {"results":[], "error_no":0}
        self.feedecommpayqData = {"results":[], "error_no":0}
        self.k12flqData = {"results":[], "error_no":0}
        self.slideqData = {"results":[], "error_no":0}
        self.vcnovelcvrqData = {"results":[], "error_no":0}
        self.vcrewardcvrqData = {"results":[], "error_no":0}
        self.vctbcvrqData = {"results":[], "error_no":0}
        self.smallvideoasq_area_eplayqData = {"results":[], "error_no":0}
        self.onlysmallvideoasq_areaData = {"results":[], "error_no":0}
        self.feedpayroiqData = {"results":[], "error_no":0}
        self.ltvqData = {"results":[], "error_no":0}
        self.ltvqMultiClassData = {"results":[], "error_no":0}
        self.eshow_convqData = {"results":[], "error_no":0}
        self.eshow_convqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no": 0, "q_name": "eshow_convq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.intentqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"intentq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.feednnnsqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feednnnsq", "q": 0.6, "pv": 1, "is_pv_conf": False}]}
        self.intentxqData_base = {"instance_error:_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"intentxq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.clkqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedclkq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.dislikeqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeddislikeq","q": 0.232,"pv": 1,"is_pv_conf":False}]}
        self.positionqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedpositionq", "q": 0.0678, "pv": 1, "is_pv_conf": False}]}
        self.positionqUeData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedpositionq_ue", "q": 0.0866, "pv": 1, "is_pv_conf": False}]}
        self.positionqEshowData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedpositionq_eshow", "q": 0.725, "pv": 1, "is_pv_conf": False}]}
        self.usqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedusq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.epvqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"epvq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.feedxqData_base = {"instance_error_no":0,"instance_results":\
                [{"q_error_no":0,"q_name":"feedxq","q": 0.222,"pv": 1,"is_pv_conf":False}]}
        self.wnsepvqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"wnsepvq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedctrqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedctrq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.wtiebaqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"wtiebaq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.roiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedroiq_sortData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq_sort","q": 0.5,"pv": 1,"is_pv_conf":False}]}

        self.unified_feedroiq_formData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_form", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_activateData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_activate", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_form2Data_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_form", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_activate2Data_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_activate", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_creditData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "credit_shallow_cvrq", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "credit_deep_cvrq", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "unified_feedroiq_credit", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.unified_feedroiq_livevideoData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_livevideo", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_livevideoDeepData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_livevideo_deep", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_livevideoProdData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_livevideo_prod", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_turnupData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_turnup", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_store_linkData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_store_link", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_dxdData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_dxd", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_assistData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_assist", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_gradeData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "grade_q0", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "grade_q1", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "grade_q2", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.unified_feedroiq_ltvData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_ltv", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.unified_feedroiq_novelData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "unified_feedroiq_novel", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedpayroiq_wx_gameData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedpayroiq_wx_game", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedroiq_dnn_formData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedroiq_dnn_form", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.feedroiq_dnn_activateData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedroiq_dnn_activate", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.feedroiq_dnn_ecommerceData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedroiq_dnn_ecommerce", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.feedroiq_dnn_paytypeData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedroiq_dnn_paytype", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.feedroiq_mod_unitid_expData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "feedroiq_mod_unitid_exp", "q": 0.5, "pv": 1,
                "is_pv_conf": False}]}
        self.feed_e2eqData_base = {"instance_error_no":0, "instance_results":\
            [{"q_error_no": 0, "q_name": "e2e_ctcvrq", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "e2e_ctrq", "q": 0.5, "pv": 1, "is_pv_conf": False},\
            {"q_error_no": 0, "q_name": "e2e_cvrq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.labelmodel_convertData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedroiq_labelmodel_convert", "q": \
                0.5, "pv": 1, "is_pv_conf": False}]}
        self.labelmodel_delayData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedroiq_labelmodel_delay", "q": \
                0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedroiq_generalData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedroiq_formData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedroiq_activateData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedbes_roiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedbes_roiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedstoreroiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedstoreroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.videoroiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"videoroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedbesroihqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedbesroihq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedbesroihqData_base0 = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name":"feedbesroihq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedbesroihqData_base1 = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name":"feedbesroihq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedbesroihqData_base2 = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name":"feedbesroihq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedbesroihqData_base3 = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name":"feedbesroihq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedbesroihq_coldboostData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name":"feedbesroihq_coldboost", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedroiqDeepData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq_deep","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedroiqGameData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq_game","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedroiqDeepGeneralData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"feedroiq_deep_general", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.feeddislikeasnnqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"feeddislikeasnnq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.besDeeproiqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "bes_deeproiq", "q": 0.000033, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "bes_delaydeeproiq", "q": 0.000044, "pv": 1, "is_pv_conf": False}]}
        self.besPayDeeproiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"bes_paydeeproiq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.besRawDeeproiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"bes_rawdeeproiq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.besRemainDeeproiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"bes_remaindeeproiq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.besWinqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_winq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.besWinqAdxData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_winq_adx", "q": 0.5, "pv": 1, "is_pv_conf": False, 
                    "reserved": '{"embedding":[0.1, 0.2, 0.3, 0.4, 0.5, 0.6]}'},
                {"q_error_no": 0, "q_name": "bes_winq_param2", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.besRemarketqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "bes_remarketq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.ocpmroiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.wconvqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedwconvq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feednnqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feednn_q","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedasqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedasq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedasqadmodelData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedasq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feedasqadmodel2Data_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"feedasq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.feedmixasqroiqformmodelData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedasq", "q": 0.5, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "feedroiq_dnn_form", "q": 0.6, "pv": 1, "is_pv_conf": False}]}
        self.feedasqad_imgmodelData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedasq", "q": 0.11, "pv": 1, "is_pv_conf": False}]}
        self.feedasqad_videomodelData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedasq", "q": 0.22, "pv": 1, "is_pv_conf": False}]}
        self.feedasqeqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedasq", "q": 10, "pv": 1, "is_pv_conf": False},\
                {"q_error_no":0,"q_name":"feedeq","q": 20,"pv": 1,"is_pv_conf":False}]}
        self.videofeedasq_feedeplayqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "videofeedasq", "q": 0.11, "pv": 1, "is_pv_conf": False}, \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.22, "pv": 1, "is_pv_conf": False}]}
        self.only_videofeedasqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "videofeedasq", "q": 0.33, "pv": 1, "is_pv_conf": False}]}
        self.videofeedasqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"videofeedasq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.smallvideoasq_eplayqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "videofeedasq", "q": 0.5, "pv": 1, "is_pv_conf": False}, \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.only_smallvideoasqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "videofeedasq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feeduserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeduserq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feeduserqxData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeduserqx","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feeduserqhcData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeduserqhc","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.feeduserqrewardvideoData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeduserqrewardvideo","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.rewardvideoctrqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"rewardvideoctrq", "q": 0.5, "pv": 1, "is_pv_conf":False}]}
        self.rewardvideocvrqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"rewardvideocvrq", "q": 0.5, "pv": 1, "is_pv_conf":False}]}
        self.rewardvideoroiqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"rewardvideoroiq", "q": 0.5, "pv": 1, "is_pv_conf":False}]}
        self.feedannqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedannq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.asqusermodelData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedasq_user_model", "q": 0.5, "pv": 1, "is_pv_conf": False,\
                "reserved": '{"embedding":[0.1, 0.2, 0.3, 0.4]}'}]}
        self.dssmQueryData_base =  {"instance_error_no":0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feedqueryq", "q": 0.5, "pv": 1, "is_pv_conf": False,\
                "weight_items": [0.1, 0.2, 0.3, 0.4]}]}
        self.examqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no": 0, "q_name": "examq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.deepcfqKnnData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "feeddeepcfq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.ocpcuserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"ocpcuserq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.imageuserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feeddnnimageq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.imageuserqvData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feeddnnimageqv", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedunifysortqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feedunifysortq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.credit_imageuserqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "credit_feeddnnimageq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.imageuserq_smallData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feeddnnimageq_small", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feeddeeproiqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "feeddeeproiq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.mtqeplayData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "mtq_eplay", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.roiuserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"feedroiuserq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.deeproiuserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"deeproiuserq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.dislikeuserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"dislikeuserq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.infor_titleqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0, "q_name":"infor_titleq", "q":0.5, "pv":1, "is_pv_conf":False}]}
        self.besannqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"besannq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.videofeedannqData_base = {"instance_error_no": 0, "instance_results": \
                [{"q_error_no": 0, "q_name": "videofeedannq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.besnovelannqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"besnovelannq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.vernovelannqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "vernovelannq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.tiebaannqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "tiebaannq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.tbctcvruserqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "tbctcvruserq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.verctcvruserqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "verctcvruserq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.abacus_verctcvruserqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "abacus_verctcvruserq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.verroinnqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "verroinnq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.besscvrannqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "besscvrannq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.besctcvruserqData_base = {"instance_error_no":0, "instance_results":\
                [{"q_error_no":0,"q_name":"besctcvrusreq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.besdeepcvruserqData_base = {"instance_error_no": 0, "instance_results":\
                [{"q_error_no": 0, "q_name": "besdeepcvruserq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedsimqData_base = {"instance_error_no":0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feedsimq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedrelqData_base = {"instance_error_no":0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feedrelq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedtbqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "gxyfeedtbq", "q": 0.6, "pv": 1, "is_pv_conf": False}]}
        self.gxyfeedtbappqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "gxyfeedtbappq", "q": 0.6, "pv": 1, "is_pv_conf": False}]}
        self.feedhcqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedhcq", "q": 0.6, "pv": 1, "is_pv_conf": False}]}
        self.feedinterestqData_base = {"instance_error_no":0, "instance_results":[ \
                {"q_error_no":0,"q_name":"feedinterestq","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.videofeedctrqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "videofeedctrq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.feedcloseqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedcloseq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.feedbesqData_base = {"instance_error_no": 0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feedbesq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedbeslqData_base = {"instance_error_no": 0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feedbesq_lq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feeddnnbesqgpuData_base = {"instance_error_no": 0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feeddnnbesqgpu", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feeddnnbesqData_base = {"instance_error_no": 0, "instance_results": [ \
            {"q_error_no": 0, "q_name": "feeddnnbesq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedimageqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedimageq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.feedeplayqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.feedeplayqAutoData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.feedeplayqNonautoData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.eplayconvqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.000015, "pv": 1, "is_pv_conf": False}]}
        self.ceplayqEplayconvqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.000033, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "ceplayq", "q": 0.000044, "pv": 1, "is_pv_conf": False}]}
        self.verticalCeplayqEplayconvqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "eplay_convq", "q": 0.000033, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "ceplayq", "q": 0.000044, "pv": 1, "is_pv_conf": False}]}
        self.feedscvrqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.000015, "pv": 1, "is_pv_conf": False}]}
        self.proqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.888, "pv": 1, "is_pv_conf": False}]}
        self.ocpmasqData_base = {"instance_error_no":0, "instance_results":[{"q_error_no":0,"q_name":"feedasq_ocpm","q": 0.5,"pv": 1,"is_pv_conf":False}]}
        self.preconvqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.reachqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedpayqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.bes_assistqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.bes_assistq1Data_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.new_besassistqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "new_besassistq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedcpc_pv_assistqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedcpc_pv_assistq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.feedecommpayqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.k12flqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "k12flq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.slideqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "slideq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.vcnovelcvrqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "vc_novelcvrq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.vcrewardcvrqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "vc_rewardcvrq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.vctbcvrqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "vc_tbcvrq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.smallvideoasq_area_eplayqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "videofeedasqarea_high", "q": 0.1, "pv": 1, "is_pv_conf": False}, \
	            {"q_error_no": 0, "q_name": "videofeedasqarea_median", "q": 0.1, "pv": 1, "is_pv_conf": False}, \
                {"q_error_no": 0, "q_name": "videofeedasqarea_low", "q": 0.1, "pv": 1, "is_pv_conf": False}, \
                {"q_error_no": 0, "q_name": "feedeplayq", "q": 0.1, "pv": 1, "is_pv_conf": False}]}
        self.onlysmallvideoasq_areaData_base = {
            "instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "videofeedasqarea_high", "q": 0.1, "pv": 1, "is_pv_conf": False}, \
	            {"q_error_no": 0, "q_name": "videofeedasqarea_median", "q": 0.1, "pv": 1, "is_pv_conf": False}, \
                {"q_error_no": 0, "q_name": "videofeedasqarea_low", "q": 0.1, "pv": 1, "is_pv_conf": False}]}
        self.feedpayroiqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "feedpayroiq", "q": 0.5, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "game_shallowq", "q": 0.5, "pv": 1, "is_pv_conf": False},
                {"q_error_no": 0, "q_name": "game_deepq", "q": 0.5, "pv": 1, "is_pv_conf": False},]}
        self.ltvqData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.ltvqMultiClassData_base = {"instance_error_no": 0, "instance_results": [ \
                {"q_error_no": 0, "q_name": "proq", "q": 0.5, "pv": 1, "is_pv_conf": False}]}
        self.intentqData['results'].append(copy.deepcopy(self.intentqData_base))
        self.intentxqData['results'].append(copy.deepcopy(self.intentxqData_base))
        self.clkqData['results'].append(copy.deepcopy(self.clkqData_base))
        self.dislikeqData['results'].append(copy.deepcopy(self.dislikeqData_base))
        self.positionqData['results'].append(copy.deepcopy(self.positionqData_base))
        self.positionqUeData['results'].append(copy.deepcopy(self.positionqUeData_base))
        self.positionqEshowData['results'].append(copy.deepcopy(self.positionqEshowData_base))
        self.usqData['results'].append(copy.deepcopy(self.usqData_base))
        self.labelmodel_convertData['results'].append(copy.deepcopy(self.labelmodel_convertData_base))
        self.labelmodel_delayData['results'].append(copy.deepcopy(self.labelmodel_delayData_base))
        self.epvqData['results'].append(copy.deepcopy(self.epvqData_base))
        self.feedxqData['results'].append(copy.deepcopy(self.feedxqData_base))
        self.wnsepvqData['results'].append(copy.deepcopy(self.wnsepvqData_base))
        self.feedctrqData['results'].append(copy.deepcopy(self.feedctrqData_base))
        self.wtiebaqData['results'].append(copy.deepcopy(self.wtiebaqData_base))
        self.roiqData['results'].append(copy.deepcopy(self.roiqData_base))
        self.feedroiq_sortData['results'].append(copy.deepcopy(self.feedroiq_sortData_base))
        self.unified_feedroiq_formData['results'].append(copy.deepcopy(self.unified_feedroiq_formData_base))
        self.unified_feedroiq_form2Data['results'].append(copy.deepcopy(self.unified_feedroiq_form2Data_base))
        self.unified_feedroiq_activateData['results'].append(copy.deepcopy(self.unified_feedroiq_activateData_base))
        self.unified_feedroiq_activate2Data['results'].append(copy.deepcopy(self.unified_feedroiq_activate2Data_base))
        self.unified_feedroiq_creditData['results'].append(copy.deepcopy(self.unified_feedroiq_creditData_base))
        self.unified_feedroiq_livevideoData['results'].append(copy.deepcopy(self.unified_feedroiq_livevideoData_base))
        self.unified_feedroiq_livevideoDeepData['results'].append(
                copy.deepcopy(self.unified_feedroiq_livevideoDeepData_base))
        self.unified_feedroiq_livevideoProdData['results'].append(
                copy.deepcopy(self.unified_feedroiq_livevideoProdData_base))
        self.unified_feedroiq_turnupData['results'].append(copy.deepcopy(self.unified_feedroiq_turnupData_base))
        self.unified_feedroiq_store_linkData['results'].append(copy.deepcopy(self.unified_feedroiq_store_linkData_base))
        self.unified_feedroiq_dxdData['results'].append(copy.deepcopy(self.unified_feedroiq_dxdData_base))
        self.unified_feedroiq_assistData['results'].append(copy.deepcopy(self.unified_feedroiq_assistData_base))
        self.unified_feedroiq_gradeData['results'].append(copy.deepcopy(self.unified_feedroiq_gradeData_base))
        self.unified_feedroiq_ltvData['results'].append(copy.deepcopy(self.unified_feedroiq_ltvData_base))
        self.unified_feedroiq_novelData['results'].append(copy.deepcopy(self.unified_feedroiq_novelData_base))
        self.feedpayroiq_wx_gameData['results'].append(copy.deepcopy(self.feedpayroiq_wx_gameData_base))
        self.feedroiq_dnn_formData['results'].append(copy.deepcopy(self.feedroiq_dnn_formData_base))
        self.feedroiq_dnn_activateData['results'].append(copy.deepcopy(self.feedroiq_dnn_activateData_base))
        self.feedroiq_dnn_ecommerceData['results'].append(copy.deepcopy(self.feedroiq_dnn_ecommerceData_base))
        self.feedroiq_dnn_paytypeData['results'].append(copy.deepcopy(self.feedroiq_dnn_paytypeData_base))
        self.feedroiq_generalData['results'].append(copy.deepcopy(self.feedroiq_generalData_base))
        self.feedroiq_formData['results'].append(copy.deepcopy(self.feedroiq_formData_base))
        self.feedroiq_activateData['results'].append(copy.deepcopy(self.feedroiq_activateData_base))
        self.feedbes_roiqData['results'].append(copy.deepcopy(self.feedbes_roiqData_base))
        self.ocpmroiqData['results'].append(copy.deepcopy(self.ocpmroiqData_base))
        self.wconvqData['results'].append(copy.deepcopy(self.wconvqData_base))
        self.feedstoreroiqData['results'].append(copy.deepcopy(self.feedstoreroiqData_base))
        self.videoroiqData['results'].append(copy.deepcopy(self.videoroiqData_base))
        self.feedbesroihqData['results'].append(copy.deepcopy(self.feedbesroihqData_base))
        self.feedbesroihqData0['results'].append(copy.deepcopy(self.feedbesroihqData_base0))
        self.feedbesroihqData1['results'].append(copy.deepcopy(self.feedbesroihqData_base1))
        self.feedbesroihqData2['results'].append(copy.deepcopy(self.feedbesroihqData_base2))
        self.feedbesroihqData3['results'].append(copy.deepcopy(self.feedbesroihqData_base3))
        self.feedbesroihq_coldboostData['results'].append(copy.deepcopy(self.feedbesroihq_coldboostData_base))
        self.feedroiqDeepData['results'].append(copy.deepcopy(self.feedroiqDeepData_base))
        self.feedroiqGameData['results'].append(copy.deepcopy(self.feedroiqGameData_base))
        self.feedroiqDeepGeneralData['results'].append(copy.deepcopy(self.feedroiqDeepGeneralData_base))
        self.feeddislikeasnnqData['results'].append(copy.deepcopy(self.feeddislikeasnnqData_base))
        self.besDeeproiqData['results'].append(copy.deepcopy(self.besDeeproiqData_base))
        self.besPayDeeproiqData['results'].append(copy.deepcopy(self.besPayDeeproiqData_base))
        self.besRawDeeproiqData['results'].append(copy.deepcopy(self.besRawDeeproiqData_base))
        self.besRemainDeeproiqData['results'].append(copy.deepcopy(self.besRemainDeeproiqData_base))
        self.besWinqData['results'].append(copy.deepcopy(self.besWinqData_base))
        self.besWinqAdxData['results'].append(copy.deepcopy(self.besWinqAdxData_base))
        self.besRemarketqData['results'].append(copy.deepcopy(self.besRemarketqData_base))
        self.feednnqData['results'].append(copy.deepcopy(self.feednnqData_base))
        self.feedasqData['results'].append(copy.deepcopy(self.feedasqData_base))
        self.feedasqadmodelData['results'].append(copy.deepcopy(self.feedasqadmodelData_base))
        self.feedasqadmodel2Data['results'].append(copy.deepcopy(self.feedasqadmodel2Data_base))
        self.feedmixasqroiqformmodelData['results'].append(copy.deepcopy(self.feedmixasqroiqformmodelData_base))
        self.feedasqad_imgmodelData['results'].append(copy.deepcopy(self.feedasqad_imgmodelData_base))
        self.feedasqad_videomodelData['results'].append(copy.deepcopy(self.feedasqad_videomodelData_base))
        self.videofeedasqData['results'].append(copy.deepcopy(self.videofeedasqData_base))
        self.feeduserqData['results'].append(copy.deepcopy(self.feeduserqData_base))
        self.feeduserqxData['results'].append(copy.deepcopy(self.feeduserqxData_base))
        self.feeduserqhcData['results'].append(copy.deepcopy(self.feeduserqhcData_base))
        self.feeduserqrewardvideoData['results'].append(copy.deepcopy(self.feeduserqrewardvideoData_base))
        self.rewardvideoctrqData['results'].append(copy.deepcopy(self.rewardvideoctrqData_base))
        self.rewardvideocvrqData['results'].append(copy.deepcopy(self.rewardvideocvrqData_base))
        self.rewardvideoroiqData['results'].append(copy.deepcopy(self.rewardvideoroiqData_base))
        self.feedannqData['results'].append(copy.deepcopy(self.feedannqData_base))
        self.asqusermodelData['results'].append(copy.deepcopy(self.asqusermodelData_base))
        self.ocpcuserqData['results'].append(copy.deepcopy(self.ocpcuserqData_base))
        self.deeproiuserqData['results'].append(copy.deepcopy(self.deeproiuserqData_base))
        self.dislikeuserqData['results'].append(copy.deepcopy(self.dislikeuserqData_base))
        self.infor_titleqData['results'].append(copy.deepcopy(self.infor_titleqData_base))
        self.dssmQueryData["results"].append(copy.deepcopy(self.dssmQueryData_base))
        self.examqData["results"].append(copy.deepcopy(self.examqData_base))
        self.deepcfqKnnData['results'].append(copy.deepcopy(self.deepcfqKnnData_base))
        self.imageuserqData['results'].append(copy.deepcopy(self.imageuserqData_base))
        self.imageuserqvData['results'].append(copy.deepcopy(self.imageuserqvData_base))
        self.feedunifysortqData['results'].append(copy.deepcopy(self.feedunifysortqData_base))
        self.credit_imageuserqData['results'].append(copy.deepcopy(self.credit_imageuserqData_base))
        self.imageuserq_smallData['results'].append(copy.deepcopy(self.imageuserq_smallData_base))
        self.feeddeeproiqData['results'].append(copy.deepcopy(self.feeddeeproiqData_base))
        self.mtqeplayData['results'].append(copy.deepcopy(self.mtqeplayData_base))
        self.roiuserqData['results'].append(copy.deepcopy(self.roiuserqData_base))
        self.besannqData['results'].append(copy.deepcopy(self.besannqData_base))
        self.videofeedannqData['results'].append(copy.deepcopy(self.videofeedannqData_base))
        self.besnovelannqData['results'].append(copy.deepcopy(self.besnovelannqData_base))
        self.vernovelannqData['results'].append(copy.deepcopy(self.vernovelannqData_base))
        self.tiebaannqData['results'].append(copy.deepcopy(self.tiebaannqData_base))
        self.tbctcvruserqData['results'].append(copy.deepcopy(self.tbctcvruserqData_base))
        self.verctcvruserqData['results'].append(copy.deepcopy(self.verctcvruserqData_base))
        self.abacus_verctcvruserqData['results'].append(copy.deepcopy(self.abacus_verctcvruserqData_base))
        self.verroinnqData['results'].append(copy.deepcopy(self.verroinnqData_base))
        self.besscvrannqData['results'].append(copy.deepcopy(self.besscvrannqData_base))
        self.besctcvruserqData['results'].append(copy.deepcopy(self.besctcvruserqData_base))
        self.besdeepcvruserqData['results'].append(copy.deepcopy(self.besdeepcvruserqData_base))
        self.feedsimqData['results'].append(copy.deepcopy(self.feedsimqData_base))
        self.feedrelqData['results'].append(copy.deepcopy(self.feedrelqData_base))
        self.feedtbqData['results'].append(copy.deepcopy(self.feedtbqData_base))
        self.gxyfeedtbappqData['results'].append(copy.deepcopy(self.gxyfeedtbappqData_base))
        self.feedhcqData['results'].append(copy.deepcopy(self.feedhcqData_base))
        self.feedinterestqData['results'].append(copy.deepcopy(self.feedinterestqData_base))
        self.videofeedctrqData['results'].append(copy.deepcopy(self.videofeedctrqData_base))
        self.feedcloseqData['results'].append(copy.deepcopy(self.feedcloseqData_base))
        self.feedbesqData['results'].append(copy.deepcopy(self.feedbesqData_base))
        self.feedbeslqData['results'].append(copy.deepcopy(self.feedbeslqData_base))
        self.feeddnnbesqgpuData['results'].append(copy.deepcopy(self.feeddnnbesqgpuData_base))
        self.feeddnnbesqData['results'].append(copy.deepcopy(self.feeddnnbesqData_base))
        self.feedimageqData['results'].append(copy.deepcopy(self.feedimageqData_base))
        self.feedeplayqData['results'].append(copy.deepcopy(self.feedeplayqData_base))
        self.feedeplayqAutoData['results'].append(copy.deepcopy(self.feedeplayqAutoData_base))
        self.feedeplayqNonautoData['results'].append(copy.deepcopy(self.feedeplayqNonautoData_base))
        self.eplayconvqData['results'].append(copy.deepcopy(self.eplayconvqData_base))
        self.ceplayqEplayconvqData['results'].append(copy.deepcopy(self.ceplayqEplayconvqData_base))
        self.verticalCeplayqEplayconvqData['results'].append(copy.deepcopy(self.verticalCeplayqEplayconvqData_base))
        self.feedscvrqData['results'].append(copy.deepcopy(self.feedscvrqData_base))
        self.proqData['results'].append(copy.deepcopy(self.proqData_base))
        self.ocpmasqData["results"].append(copy.deepcopy(self.ocpmasqData_base))
        self.feednnnsqData['results'].append(copy.deepcopy(self.feednnnsqData_base))
        self.preconvqData['results'].append(copy.deepcopy(self.preconvqData_base))
        self.feedpayqData['results'].append(copy.deepcopy(self.feedpayqData_base))
        self.bes_assistqData['results'].append(copy.deepcopy(self.bes_assistqData_base))
        self.bes_assistq1Data['results'].append(copy.deepcopy(self.bes_assistq1Data_base))
        self.new_besassistqData['results'].append(copy.deepcopy(self.new_besassistqData_base))
        self.feedcpc_pv_assistqData['results'].append(copy.deepcopy(self.feedcpc_pv_assistqData_base))
        self.feedecommpayqData['results'].append(copy.deepcopy(self.feedpayqData_base))
        self.reachqData['results'].append(copy.deepcopy(self.reachqData_base))
        self.k12flqData['results'].append(copy.deepcopy(self.k12flqData_base))
        self.smallvideoasq_area_eplayqData['results'].append(copy.deepcopy(self.smallvideoasq_area_eplayqData_base))
        self.onlysmallvideoasq_areaData['results'].append(copy.deepcopy(self.onlysmallvideoasq_areaData_base))
        self.feedpayroiqData['results'].append(copy.deepcopy(self.feedpayroiqData_base))
        self.ltvqData['results'].append(copy.deepcopy(self.ltvqData_base))
        self.ltvqMultiClassData['results'].append(copy.deepcopy(self.ltvqMultiClassData_base))
        self.slideqData['results'].append(copy.deepcopy(self.slideqData_base))
        self.eshow_convqData['results'].append(copy.deepcopy(self.eshow_convqData_base))
        self.vcnovelcvrqData['results'].append(copy.deepcopy(self.vcnovelcvrqData_base))
        self.vcrewardcvrqData['results'].append(copy.deepcopy(self.vcrewardcvrqData_base))
        self.vctbcvrqData['results'].append(copy.deepcopy(self.vctbcvrqData_base))

    def toString(self):
        """
        将文件内容转换为字符串输出，返回文件内容字符串
        """
        str_content = "/intentq/wise/ctr\t"
        str_content += json.dumps(
            self.intentqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/wnsepvq/wns/predict\t"
        str_content += json.dumps(
                self.wnsepvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/ctr\t"
        str_content += json.dumps(
                self.feedctrqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/wtiebaq/wise/predict\t"
        str_content += json.dumps(
                self.wtiebaqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedepvq/wise/pvr\t"
        str_content += json.dumps(
            self.epvqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedxq/wise/predict\t"
        str_content += json.dumps(
            self.feedxqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/predict\t"
        str_content += json.dumps(
                self.roiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/predict_sort\t"
        str_content += json.dumps(
                self.feedroiq_sortData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_activate/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_activateData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_activate/wise/predict_new\t"
        str_content += json.dumps(
                self.unified_feedroiq_activate2Data,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_credit/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_creditData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_livevideo/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_livevideoData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_livevideo_deep/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_livevideoDeepData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_livevideo_prod/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_livevideoProdData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_turnup/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_turnupData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_store_link/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_store_linkData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_dxd/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_dxdData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_assist/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_assistData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_grade/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_gradeData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_ltv/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_ltvData,
                ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_novel/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_novelData,
                ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpayroiq_wx_game/wise/predict\t"
        str_content += json.dumps(
                self.feedpayroiq_wx_gameData,
                ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_form/wise/predict\t"
        str_content += json.dumps(
                self.unified_feedroiq_formData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unified_feedroiq_form/wise/predict_new\t"
        str_content += json.dumps(
                self.unified_feedroiq_form2Data,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/feedroiq_dnn_form\t"
        str_content += json.dumps(
                self.feedroiq_dnn_formData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/feedroiq_dnn_activate\t"
        str_content += json.dumps(
                self.feedroiq_dnn_activateData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/feedroiq_mod_unitid_exp\t"
        str_content += json.dumps(
                self.feedroiq_mod_unitid_expData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/feed_e2eq\t"
        str_content += json.dumps(
                self.feed_e2eqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/feedroiq_dnn_ecommerce\t"
        str_content += json.dumps(
                self.feedroiq_dnn_ecommerceData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/feedroiq_dnn_paytype\t"
        str_content += json.dumps(
                self.feedroiq_dnn_paytypeData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/predict_general\t"
        str_content += json.dumps(
                self.feedroiq_generalData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/predict_form\t"
        str_content += json.dumps(
                self.feedroiq_formData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq/wise/predict_activate\t"
        str_content += json.dumps(
                self.feedroiq_activateData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedbesroiq/wise/predict\t"
        str_content += json.dumps(
                self.feedbes_roiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedclkq/wise/predict\t"
        str_content += json.dumps(
                self.clkqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feeddislikeq/wise/predict\t"
        str_content += json.dumps(
                self.dislikeqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpositionq/wise/predict\t"
        str_content += json.dumps(
                self.positionqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpositionq/wise/positionq_ue_lr\t"
        str_content += json.dumps(
                self.positionqUeData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpositionq/wise/positionq_eshow\t"
        str_content += json.dumps(
                self.positionqEshowData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/usq\t"
        str_content += json.dumps(
                self.usqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_labelmodel_convert/wise/predict\t"
        str_content += json.dumps(
                self.labelmodel_convertData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_labelmodel_delay/wise/predict\t"
        str_content += json.dumps(
                self.labelmodel_delayData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feedwconvq/wise/predict\t"
        str_content += json.dumps(
                self.wconvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedstoreroiq/wise/predict\t"
        str_content += json.dumps(
                self.feedstoreroiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/videoroiq/wise/predict\t"
        str_content += json.dumps(
                self.videoroiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedbesroiq_abacus/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feedbesroiq_abacus_0/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihqData0,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feedbesroiq_abacus_1/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihqData1,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feedbesroiq_abacus_2/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihqData2,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feedbesroiq_abacus_3/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihqData3,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedbesroiq_abacus_coldboost/wise/predict\t"
        str_content += json.dumps(
                self.feedbesroihq_coldboostData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_deep/wise/predict\t"
        str_content += json.dumps(
                self.feedroiqDeepData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_game/wise/predict\t"
        str_content += json.dumps(
                self.feedroiqGameData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_deep_general/wise/predict\t"
        str_content += json.dumps(
                self.feedroiqDeepGeneralData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feeddislikeasnnq/wise/predict\t"
        str_content += json.dumps(
                self.feeddislikeasnnqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_deeproiq/wise/predict\t"
        str_content += json.dumps(
                self.besDeeproiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_paydeeproiq/wise/predict\t"
        str_content += json.dumps(
                self.besPayDeeproiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_rawdeeproiq/wise/predict\t"
        str_content += json.dumps(
                self.besRawDeeproiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_remaindeeproiq/wise/predict\t"
        str_content += json.dumps(
                self.besRemainDeeproiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_winq/wise/predict\t"
        str_content += json.dumps(
                self.besWinqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_winq_adx/wise/predict\t"
        str_content += json.dumps(
                self.besWinqAdxData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_remarketq/wise/predict\t"
        str_content += json.dumps(
                self.besRemarketqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/ctr\t"
        str_content += json.dumps(
                self.feednnqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/asq\t"
        str_content += json.dumps(
                self.feedasqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')
        str_content += "\n/feed/asq/ad_model\t"
        str_content += json.dumps(
                self.feedasqadmodelData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')
        str_content += "\n/feed/asq/ad_model_new\t"
        str_content += json.dumps(
                self.feedasqadmodel2Data,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/mixcmd/wise/mixq\t"
        str_content += json.dumps(
                self.feedmixasqroiqformmodelData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/asq/ad_img_model\t"
        str_content += json.dumps(
                self.feedasqad_imgmodelData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/asq/ad_video_model\t"
        str_content += json.dumps(
                self.feedasqad_videomodelData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/ctrq_eplayq\t"
        str_content += json.dumps(
                self.videofeedasq_feedeplayqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/only_ctrq\t"
        str_content += json.dumps(
                self.only_videofeedasqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/smallvideoasq_eplayq\t"
        str_content += json.dumps(
                self.smallvideoasq_eplayqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/only_smallvideoasq\t"
        str_content += json.dumps(
                self.only_smallvideoasqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/videofeedasq\t"
        str_content += json.dumps(
                self.videofeedasqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/user\t"
        str_content += json.dumps(
                self.feeduserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/userx\t"
        str_content += json.dumps(
                self.feeduserqxData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/userhc\t"
        str_content += json.dumps(
                self.feeduserqhcData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/userrv\t"
        str_content += json.dumps(
                self.feeduserqrewardvideoData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/rewardvideo/ctrq\t"
        str_content += json.dumps(
                self.rewardvideoctrqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/rewardvideo/cvrq\t"
        str_content += json.dumps(
                self.rewardvideocvrqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/rewardvideo/roiq\t"
        str_content += json.dumps(
                self.rewardvideoroiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/ann\t"
        str_content += json.dumps(
                self.feedannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/ocpcuserq\t"
        str_content += json.dumps(
                self.ocpcuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/dnnimageq\t"
        str_content += json.dumps(
                self.imageuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/dnnimageqv\t"
        str_content += json.dumps(
                self.imageuserqvData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/unifysortq/feed/predict\t"
        str_content += json.dumps(
                self.feedunifysortqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/credit_dnnimageq\t"
        str_content += json.dumps(
                self.credit_imageuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/dnnimageq_small\t"
        str_content += json.dumps(
                self.imageuserq_smallData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/feeddeeproiq\t"
        str_content += json.dumps(
                self.feeddeeproiqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/mtq_eplay\t"
        str_content += json.dumps(
                self.mtqeplayData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/feedqueryq\t"
        str_content += json.dumps(
                self.dssmQueryData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode("gbk")

        str_content += "\n/feed/as/examq\t"
        str_content += json.dumps(
                self.examqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode("gbk")

        str_content += "\n/feed/as/roiuserq\t"
        str_content += json.dumps(
                self.roiuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/deeproiuserq\t"
        str_content += json.dumps(
                self.deeproiuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/dislikeuserq\t"
        str_content += json.dumps(
                self.dislikeuserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/infor_titleq\t"
        str_content += json.dumps(
                self.infor_titleqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/besannq\t"
        str_content += json.dumps(
                self.besannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')
        
        str_content += "\n/feed/as/videofeedannq\t"
        str_content += json.dumps(
                self.videofeedannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feed/as/besnovelannq\t"
        str_content += json.dumps(
                self.besnovelannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/vernovelannq\t"
        str_content += json.dumps(
                self.vernovelannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/tiebaannq\t"
        str_content += json.dumps(
                self.tiebaannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/tbctcvruserq\t"
        str_content += json.dumps(
                self.tbctcvruserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/verctcvruserq\t"
        str_content += json.dumps(
                self.verctcvruserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/abacus_verctcvruserq\t"
        str_content += json.dumps(
                self.abacus_verctcvruserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/verroinnq\t"
        str_content += json.dumps(
                self.verroinnqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/besscvrannq\t"
        str_content += json.dumps(
                self.besscvrannqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/feed/as/besctcvruserq\t"
        str_content += json.dumps(
                self.besctcvruserqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/sim\t"
        str_content += json.dumps(
                self.feedsimqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/rel\t"
        str_content += json.dumps(
                self.feedrelqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')


        str_content += "\n/gxyfeedtbq/wise/predict\t"
        str_content += json.dumps(
                self.feedtbqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/tbdnn/asq\t"
        str_content += json.dumps(
                self.gxyfeedtbappqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedhcq/wise/predict\t"
        str_content += json.dumps(
                self.feedhcqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/intentxq\t"
        str_content += json.dumps(
                self.intentxqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/gxyvideofeedctrq/wise/predict\t"
        str_content += json.dumps(
                self.videofeedctrqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/interestq\t"
        str_content += json.dumps(
                self.feedinterestqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/bes\t"
        str_content += json.dumps(
            self.feedbesqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/bes_lq\t"
        str_content += json.dumps(
            self.feedbeslqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')
 
        str_content += "\n/feed/bes/asq_gpu\t"
        str_content += json.dumps(
            self.feeddnnbesqgpuData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')
 
        str_content += "\n/feed/bes/asq\t"
        str_content += json.dumps(
            self.feeddnnbesqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/imageq\t"
        str_content += json.dumps(
            self.feedimageqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/asq/user_model_pdd\t"
        str_content += json.dumps(
                self.asqusermodelData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/eplayq\t"
        str_content += json.dumps(
                self.feedeplayqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/eplayq_abacus_auto\t"
        str_content += json.dumps(
                self.feedeplayqAutoData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/eplayq_abacus_nonauto\t"
        str_content += json.dumps(
                self.feedeplayqNonautoData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/eplay_convq\t"
        str_content += json.dumps(
                self.eplayconvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/ceplayq_eplay_convq\t"
        str_content += json.dumps(
                self.ceplayqEplayconvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/vertical_eplay_convq\t"
        str_content += json.dumps(
                self.verticalCeplayqEplayconvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedscvrq/wise/predict\t"
        str_content += json.dumps(
                self.feedscvrqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/as/proq\t"
        str_content += json.dumps(
            self.proqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedroiq_ocpm/wise/predict\t"
        str_content += json.dumps(
            self.ocpmroiqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/dnnns/asq\t"
        str_content += json.dumps(
                self.feednnnsqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/preconvq/wise/predict\t"
        str_content += json.dumps(
                self.preconvqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/reachq/wise/predict\t"
        str_content += json.dumps(
                self.reachqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpayq/wise/predict\t"
        str_content += json.dumps(
            self.feedpayqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_assistq/wise/predict\t"
        str_content += json.dumps(
            self.bes_assistqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/bes_assistq1/wise/predict\t"
        str_content += json.dumps(
            self.bes_assistq1Data,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')
        str_content += "\n/new_besassistq/wise/predict\t"
        str_content += json.dumps(
            self.new_besassistqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedcpc_pv_assistq/wise/predict\t"
        str_content += json.dumps(
            self.feedcpc_pv_assistqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedecommpayq/wise/predict\t"
        str_content += json.dumps(
            self.feedecommpayqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/k12flq/wise/predict\t"
        str_content += json.dumps(
            self.k12flqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/slideq\t"
        str_content += json.dumps(
            self.slideqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/vc/asq/novelcvrq\t"
        str_content += json.dumps(
            self.vcnovelcvrqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/vc/asq/rewardcvrq\t"
        str_content += json.dumps(
            self.vcrewardcvrqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/vc/asq/tbcvrq\t"
        str_content += json.dumps(
            self.vctbcvrqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/smallvideoasq_area_eplayq\t"
        str_content += json.dumps(
                self.smallvideoasq_area_eplayqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feed/wise/only_smallvideoasq_area\t"
        str_content += json.dumps(
                self.onlysmallvideoasq_areaData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        str_content += "\n/feedpayroiq/wise/predict\t"
        str_content += json.dumps(
            self.feedpayroiqData,
            ensure_ascii=False,
            encoding='gbk'
        ).encode('gbk')

        str_content += "\n/ltvq/wise/predict\t"
        str_content += json.dumps(
            self.ltvqData,
            ensure_ascii=False,
            encoding='gbk',
        ).encode('gbk')

        str_content += "\n/ltvq_multi_class/wise/predict\t"
        str_content += json.dumps(
            self.ltvqMultiClassData,
            ensure_ascii=False,
            encoding='gbk',
        ).encode('gbk')

        str_content += "\n/feed/as/eshow_convq\t"
        str_content += json.dumps(
                self.eshow_convqData,
                ensure_ascii=False,
                encoding='gbk'
        ).encode('gbk')

        return str_content

    def upPredictorWnsepvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置广告的wnsepvq数据"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.wnsepvqData["results"] = []
        for j in range(len(dictlist)):
            self.wnsepvqData["results"].append(copy.deepcopy(self.wnsepvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.wnsepvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        #处理每一条广告(pair)的q
                        isexist='q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'wnsepvq':
                            index = 0
                        else:
                            raise FeedAsModuleError, "q_name 字段没有设置,q_name key 对应设置的value不对，目前只能有personal_q或basic_q"
                        for key_ins in instance_results[k].keys():
                            self.wnsepvqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
    def upPredictorIntentqData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.intentqData["results"] = []
        for j in range(len(dictlist)):
            self.intentqData["results"].append(copy.deepcopy(self.intentqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.intentqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'intentq':
                            index = 0
                        else:
                            FeedAsModuleError, "intentq q_name目前只能为intentq"

                        for key_ins in instance_results[k].keys():
                            self.intentqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeednnnsqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feednnnsq Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feednnnsqData["results"] = []
        for j in range(len(dictlist)):
            self.feednnnsqData["results"].append(copy.deepcopy(self.feednnnsqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feednnnsqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feednnnsq':
                            index = 0
                        else:
                            FeedAsModuleError, "feednnnsq q_name目前只能为feednnnsq"
                        for key_ins in instance_results[k].keys():
                            self.feednnnsqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorIntentxqData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.intentxqData["results"] = []
        for j in range(len(dictlist)):
            self.intentxqData["results"].append(copy.deepcopy(self.intentxqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.intentxqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'intentxq':
                            index = 0
                        else:
                            FeedAsModuleError, "intentxq q_name目前只能为intentxq"

                        for key_ins in instance_results[k].keys():
                            self.intentxqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorClkqData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.clkqData["results"] = []
        for j in range(len(dictlist)):
            self.clkqData["results"].append(copy.deepcopy(self.clkqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.clkqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedclkq':
                            index = 0
                        else:
                            FeedAsModuleError, "feed clkq q_name目前只能为feedclkq"

                        for key_ins in instance_results[k].keys():
                            self.clkqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorDislikeqData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.dislikeqData["results"] = []
        for j in range(len(dictlist)):
            self.dislikeqData["results"].append(copy.deepcopy(self.dislikeqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.dislikeqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddislikeq':
                            index = 0
                        else:
                            FeedAsModuleError, "feed dislikeq q_name目前只能为feeddislikeq"

                        for key_ins in instance_results[k].keys():
                            self.dislikeqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorPositionqData(self, dictlist, predictstubdata_path, temp_file):
        """设置positionq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.positionqData["results"] = []
        for j in range(len(dictlist)):
            self.positionqData["results"].append(copy.deepcopy(self.positionqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.positionqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpositionq':
                            index = 0
                        else:
                            FeedAsModuleError, "feed positionq q_name目前只能为feedpositionq"

                        for key_ins in instance_results[k].keys():
                            self.positionqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorPositionqUeData(self, dictlist, predictstubdata_path, temp_file):
        """设置positionq_ue值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.positionqUeData["results"] = []
        for j in range(len(dictlist)):
            self.positionqUeData["results"].append(copy.deepcopy(self.positionqUeData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.positionqUeData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpositionq_ue':
                            index = 0
                        else:
                            FeedAsModuleError, "feed positionq_ue q_name目前只能为feedpositionq_ue"

                        for key_ins in instance_results[k].keys():
                            self.positionqUeData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorPositionqEshowData(self, dictlist, predictstubdata_path, temp_file):
        """设置positionq_eshow值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.positionqEshowData["results"] = []
        for j in range(len(dictlist)):
            self.positionqEshowData["results"].append(copy.deepcopy(self.positionqEshowData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.positionqEshowData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpositionq_eshow':
                            index = 0
                        else:
                            FeedAsModuleError, "feed positionq_eshow q_name目前只能为feedpositionq_eshow"

                        for key_ins in instance_results[k].keys():
                            self.positionqEshowData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUsqData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.usqData["results"] = []
        for j in range(len(dictlist)):
            self.usqData["results"].append(copy.deepcopy(self.usqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.usqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedusq':
                            index = 0
                        else:
                            FeedAsModuleError, "feed usq q_name目前只能为feedusq"

                        for key_ins in instance_results[k].keys():
                            self.usqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorLabelmodelConvertData(self, dictlist, predictstubdata_path, temp_file):
        """设置labelmodel_convertq"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.labelmodel_convertData["results"] = []
        for j in range(len(dictlist)):
            self.labelmodel_convertData["results"].append(copy.deepcopy(self.labelmodel_convertData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.labelmodel_convertData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_labelmodel_convert':
                            index = 0
                        else:
                            FeedAsModuleError, "labelmodel_convertData q_name目前只能为feedroiq_labelmodel_convert"

                        for key_ins in instance_results[k].keys():
                            self.labelmodel_convertData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorLabelmodelDelayData(self, dictlist, predictstubdata_path, temp_file):
        """设置意图Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.labelmodel_delayData["results"] = []
        for j in range(len(dictlist)):
            self.labelmodel_delayData["results"].append(copy.deepcopy(self.labelmodel_delayData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.labelmodel_delayData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_labelmodel_delay':
                            index = 0
                        else:
                            FeedAsModuleError, "labelmodel_delayData q_name目前只能为feedroiq_labelmodel_delay"

                        for key_ins in instance_results[k].keys():
                            self.labelmodel_delayData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                     raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorEpvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置epv Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.epvqData["results"] = []
        for j in range(len(dictlist)):
            self.epvqData["results"].append(copy.deepcopy(self.epvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.epvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedepvq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedepvq q_name目前只能为feedepvq"

                        for key_ins in instance_results[k].keys():
                            self.epvqData["results"][j][key][index][key_ins]= \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedxqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedxq Q值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedxqData["results"] = []
        for j in range(len(dictlist)):
            self.feedxqData["results"].append(copy.deepcopy(self.feedxqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedxqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedxq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedxq q_name目前只能为feedxq"

                        for key_ins in instance_results[k].keys():
                            self.feedxqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedCtrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedctrqData["results"] = []
        for j in range(len(dictlist)):
            self.feedctrqData["results"].append(copy.deepcopy(self.feedctrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedctrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedctrq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedctrq q_name目前只能为feedctrq"

                        for key_ins in instance_results[k].keys():
                            self.feedctrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorWtiebaqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.wtiebaqData["results"] = []
        for j in range(len(dictlist)):
            self.wtiebaqData["results"].append(copy.deepcopy(self.wtiebaqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.wtiebaqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'wtiebaq':
                            index = 0
                        else:
                            FeedAsModuleError, "wtiebaq q_name目前只能为wtiebaq"

                        for key_ins in instance_results[k].keys():
                            self.wtiebaqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorRoiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED ROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.roiqData["results"] = []
        for j in range(len(dictlist)):
            self.roiqData["results"].append(copy.deepcopy(self.roiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.roiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "roiq q_name目前只能为roiq"

                        for key_ins in instance_results[k].keys():
                            self.roiqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqSortData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_sort值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_sortData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_sortData["results"].append(copy.deepcopy(self.feedroiq_sortData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_sortData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_sort':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_sort q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_sortData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqFormData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_formData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_formData["results"].append(copy.deepcopy(self.unified_feedroiq_formData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_formData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_form':
                            index = 0
                        else:
                            FeedAsModuleError, "q_name目前只能为unified_feedroiq_form"

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_formData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqForm2Data(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_form2Data["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_form2Data["results"].append(copy.deepcopy(self.unified_feedroiq_form2Data_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_form2Data["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_form':
                            index = 0
                        else:
                            FeedAsModuleError, "q_name目前只能为unified_feedroiq_form"

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_form2Data["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqActivateData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_activateData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_activateData["results"].append(copy.deepcopy(self.unified_feedroiq_activateData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_activateData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_activate':
                            index = 0
                        else:
                            FeedAsModuleError, "q_name目前只能为unified_feedroiq_activate"

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_activateData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqActivate2Data(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_activate2Data["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_activate2Data["results"].append \
                (copy.deepcopy(self.unified_feedroiq_activate2Data_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_activate2Data["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_activate':
                            index = 0
                        else:
                            FeedAsModuleError, "q_name目前只能为unified_feedroiq_activate"

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_activate2Data["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqLivevideoDeepData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_livevideoDeepData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_livevideoDeepData["results"].append(
                    copy.deepcopy(self.unified_feedroiq_livevideoDeepData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_livevideoDeepData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_livevideo_deep':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_livevideo_deep")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_livevideoDeepData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
 
    def upPredictorUnifiedFeedroiqLivevideoData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_livevideoData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_livevideoData["results"].append(copy.deepcopy(self.unified_feedroiq_livevideoData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_livevideoData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_livevideo':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_livevideo")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_livevideoData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqLivevideoProdData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_livevideoProdData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_livevideoProdData["results"].append(
                    copy.deepcopy(self.unified_feedroiq_livevideoProdData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_livevideoProdData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_livevideo_prod':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_livevideo_prod")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_livevideoProdData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqDxdData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_dxdData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_dxdData["results"].append(
                    copy.deepcopy(self.unified_feedroiq_dxdData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_dxdData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_dxd':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_dxd")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_dxdData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorUnifiedFeedroiqTurnupData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_turnupData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_turnupData["results"].append(copy.deepcopy(self.unified_feedroiq_turnupData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_turnupData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_turnup':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_turnup")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_turnupData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqStoreLinkData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_store_linkData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_store_linkData["results"]\
                .append(copy.deepcopy(self.unified_feedroiq_store_linkData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_store_linkData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_store_link':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_store_link")
 
                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_store_linkData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorUnifiedFeedroiqCreditData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_creditData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_creditData["results"].append(copy.deepcopy(self.unified_feedroiq_creditData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_creditData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_credit':
                            index = 0
                        elif q_name == 'credit_shallow_cvrq':
                            index = 1
                        elif q_name == 'credit_deep_cvrq':
                            index = 2
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_credit," \
                                                    "credit_shallow_cvrq,credit_deep_cvrq之一")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_creditData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorUnifiedFeedroiqAssistData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_assistData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_assistData["results"].append(copy.deepcopy(self.unified_feedroiq_assistData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_assistData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_assist':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_assist")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_assistData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqGradeData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""

        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_gradeData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_gradeData["results"].append(copy.deepcopy(self.unified_feedroiq_gradeData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_gradeData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'grade_q0':
                            index = 0
                        elif q_name == 'grade_q1':
                            index = 1
                        elif q_name == 'grade_q2':
                            index = 2
                        elif q_name == 'grade_q3':
                            index = 3
                        elif q_name == 'grade_q4':
                            index = 4
                        else:
                            raise FeedAsModuleError("q_name目前只能为grade_q[x]")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_gradeData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqLtvData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_ltvData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_ltvData["results"].append(copy.deepcopy(self.unified_feedroiq_ltvData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_ltvData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_ltv':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_ltv")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_ltvData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorUnifiedFeedroiqNovelData(self, dictlist, predictstubdata_path, temp_file):
        """设置unified_feedroiq_novel值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.unified_feedroiq_novelData["results"] = []
        for j in range(len(dictlist)):
            self.unified_feedroiq_novelData["results"].append(
                copy.deepcopy(self.unified_feedroiq_novelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.unified_feedroiq_novelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'unified_feedroiq_novel':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为unified_feedroiq_novel")

                        for key_ins in instance_results[k].keys():
                            self.unified_feedroiq_novelData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
    
    def upPredictorFeedpayroiqWxGameData(self, dictlist, predictstubdata_path, temp_file):
        """设置unified_feedroiq_novel值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedpayroiq_wx_gameData["results"] = []
        for j in range(len(dictlist)):
            self.feedpayroiq_wx_gameData["results"].append(
                copy.deepcopy(self.feedpayroiq_wx_gameData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedpayroiq_wx_gameData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpayroiq_wx_game':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为feedpayroiq_wx_game")

                        for key_ins in instance_results[k].keys():
                            self.feedpayroiq_wx_gameData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorEshowconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置eshow_convq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.eshow_convqData["results"] = []
        for j in range(len(dictlist)):
            self.eshow_convqData["results"].append(copy.deepcopy(self.eshow_convqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.eshow_convqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'eshow_convq':
                            index = 0
                        else:
                            raise FeedAsModuleError("q_name目前只能为eshow_convq")

                        for key_ins in instance_results[k].keys():
                            self.eshow_convqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqdnnformData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_dnn_formData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_dnn_formData["results"].append(copy.deepcopy(self.feedroiq_dnn_formData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_dnn_formData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_dnn_form':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_dnn_form q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_dnn_formData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqdnnactivateData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_dnn_activateData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_dnn_activateData["results"].append(copy.deepcopy(self.feedroiq_dnn_activateData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_dnn_activateData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_dnn_activate':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_dnn_activate q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_dnn_activateData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqModUnitidExpData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_mod_unitid_expData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_mod_unitid_expData["results"].append(copy.deepcopy(self.feedroiq_mod_unitid_expData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_mod_unitid_expData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_mod_unitid_exp':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_mod_unitid_exp q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_mod_unitid_expData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedE2eqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feed_e2e值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feed_e2eqData["results"] = []
        for j in range(len(dictlist)):
            self.feed_e2eqData["results"].append(copy.deepcopy(self.feed_e2eqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feed_e2eqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'e2e_ctcvrq':
                            index = 0
                        elif q_name == 'e2e_ctrq':
                            index = 1
                        elif q_name == 'e2e_cvrq':
                            index = 2
                        else:
                            FeedAsModuleError, "feed_e2eq q_name目前只能为e2e_ctcvrq, e2e_cvrq 或者e2e_ctr"

                        for key_ins in instance_results[k].keys():
                            self.feed_e2eqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqdnnecommerceData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_dnn_ecommerceData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_dnn_ecommerceData["results"].append(copy.deepcopy(self.feedroiq_dnn_ecommerceData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_dnn_ecommerceData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_dnn_ecommerce':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_dnn_ecommerce q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_dnn_ecommerceData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqdnnpaytypeData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_dnn值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_dnn_paytypeData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_dnn_paytypeData["results"].append(copy.deepcopy(self.feedroiq_dnn_paytypeData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_dnn_paytypeData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_dnn_paytype':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_dnn_paytype q_name目前只能为feedroiq_sort"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_dnn_paytypeData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqGeneralData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_general值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_generalData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_generalData["results"].append(copy.deepcopy(self.feedroiq_generalData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_generalData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_general q_name目前只能为feedroiq"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_generalData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqFormData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_form值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_formData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_formData["results"].append(copy.deepcopy(self.feedroiq_formData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_formData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_form q_name目前只能为feedroiq"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_formData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedroiqActivateData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedroiq_activate值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiq_activateData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiq_activateData["results"].append(copy.deepcopy(self.feedroiq_activateData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiq_activateData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_activate':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_activate q_name目前只能为feedroiq"

                        for key_ins in instance_results[k].keys():
                            self.feedroiq_activateData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBES ROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbes_roiqData["results"] = []
        for j in range(len(dictlist)):
            self.feedbes_roiqData["results"].append(copy.deepcopy(self.feedbes_roiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbes_roiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbes_roiq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedbes_roiq q_name目前只能为feedbes_roiq"

                        for key_ins in instance_results[k].keys():
                            self.feedbes_roiqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorWconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED WCONVQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.wconvqData["results"] = []
        for j in range(len(dictlist)):
            self.wconvqData["results"].append(copy.deepcopy(self.wconvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.wconvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedwconvq':
                            index = 0
                        else:
                            FeedAsModuleError, "wconvq q_name目前只能为feedconvq"

                        for key_ins in instance_results[k].keys():
                            self.wconvqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedStoreRoiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED STOREROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedstoreroiqData["results"] = []
        for j in range(len(dictlist)):
            self.feedstoreroiqData["results"].append(copy.deepcopy(self.feedstoreroiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedstoreroiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedstoreroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedstoreroiq q_name目前只能为feedstoreroiq"

                        for key_ins in instance_results[k].keys():
                            self.feedstoreroiqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiHqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihqData["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihqData["results"].append(copy.deepcopy(self.feedbesroihqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq q_name目前只能为feedbesroihq, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiHqData0(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihqData0["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihqData0["results"].append(copy.deepcopy(self.feedbesroihqData_base0))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihqData0["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq q_name目前只能为feedbesroihq, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihqData0["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiHqData1(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihqData1["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihqData1["results"].append(copy.deepcopy(self.feedbesroihqData_base1))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihqData1["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq q_name目前只能为feedbesroihq, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihqData1["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiHqData2(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihqData2["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihqData2["results"].append(copy.deepcopy(self.feedbesroihqData_base2))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihqData2["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq q_name目前只能为feedbesroihq, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihqData2["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedBesRoiHqData3(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihqData3["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihqData3["results"].append(copy.deepcopy(self.feedbesroihqData_base3))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihqData3["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq q_name目前只能为feedbesroihq, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihqData3["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorFeedBesRoiHqColdboostData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDBESROIHQ_COLDBOOST值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesroihq_coldboostData["results"] = []
        for j in range(len(dictlist)):
            self.feedbesroihq_coldboostData["results"].append(copy.deepcopy(self.feedbesroihq_coldboostData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesroihq_coldboostData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesroihq_coldboost':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedbesroihq_coldboost"\
                                                    " q_name目前只能为feedbesroihq_coldboost, qname[%s]" % q_name)

                        for key_ins in instance_results[k].keys():
                            self.feedbesroihq_coldboostData["results"][j][key][index][key_ins] \
                                                            = instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorVideoRoiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置VIDEOROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.videoroiqData["results"] = []
        for j in range(len(dictlist)):
            self.videoroiqData["results"].append(copy.deepcopy(self.videoroiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.videoroiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videoroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "videoroiq q_name目前只能为videoroiq"

                        for key_ins in instance_results[k].keys():
                            self.videoroiqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedRoiqDeepData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDROIQ DEEP 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiqDeepData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiqDeepData["results"].append(copy.deepcopy(self.feedroiqDeepData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiqDeepData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_deep':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_deep q_name目前只能为feedroiq_deep"

                        for key_ins in instance_results[k].keys():
                            self.feedroiqDeepData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedRoiqGameData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDROIQ GAME 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiqGameData["results"] = []
        for j in range(len(dictlist)):
            self.feedroiqGameData["results"].append(copy.deepcopy(self.feedroiqGameData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiqGameData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_game':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_game q_name目前只能为feedroiq_game"

                        for key_ins in instance_results[k].keys():
                            self.feedroiqGameData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedRoiqDeepGeneralData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDROIQ DEEP GENERAL 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedroiqDeepGeneralData ["results"] = []
        for j in range(len(dictlist)):
            self.feedroiqDeepGeneralData ["results"].append(copy.deepcopy(self.feedroiqDeepGeneralData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedroiqDeepGeneralData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_deep_general':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiq_deep_general q_name目前只能为feedroiq_deep_general"

                        for key_ins in instance_results[k].keys():
                            self.feedroiqDeepGeneralData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorfeeddislikeasnnqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feeddislikeasnnq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeddislikeasnnqData ["results"] = []
        for j in range(len(dictlist)):
            self.feeddislikeasnnqData ["results"].append(copy.deepcopy(self.feeddislikeasnnqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeddislikeasnnqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddislikeasnnq':
                            index = 0
                        else:
                            FeedAsModuleError, "feeddislikeasnnq q_name目前只能为feedroiq_deep_general"

                        for key_ins in instance_results[k].keys():
                            self.feeddislikeasnnqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesDeeproiqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_DEEPROIQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besDeeproiqData["results"] = []
        for j in range(len(dictlist)):
            self.besDeeproiqData["results"].append(copy.deepcopy(self.besDeeproiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besDeeproiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        for key_ins in instance_results[k].keys():
                            self.besDeeproiqData["results"][j][key][k][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesPayDeeproiqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_PAYDEEPROIQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besPayDeeproiqData["results"] = []
        for j in range(len(dictlist)):
            self.besPayDeeproiqData["results"].append(copy.deepcopy(self.besPayDeeproiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besPayDeeproiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_paydeeproiq':
                            index = 0
                        else:
                            FeedAsModuleError, "bes_paydeeproiq q_name目前只能为bes_paydeeproiq"

                        for key_ins in instance_results[k].keys():
                            self.besPayDeeproiqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesRawDeeproiqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_RAWDEEPROIQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besRawDeeproiqData["results"] = []
        for j in range(len(dictlist)):
            self.besRawDeeproiqData["results"].append(copy.deepcopy(self.besRawDeeproiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besRawDeeproiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_rawdeeproiq':
                            index = 0
                        else:
                            FeedAsModuleError, "bes_rawdeeproiq q_name目前只能为bes_rawdeeproiq"

                        for key_ins in instance_results[k].keys():
                            self.besRawDeeproiqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesRemainDeeproiqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_REMAINDEEPROIQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besRemainDeeproiqData["results"] = []
        for j in range(len(dictlist)):
            self.besRemainDeeproiqData["results"].append(copy.deepcopy(self.besRemainDeeproiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besRemainDeeproiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_remaindeeproiq':
                            index = 0
                        else:
                            FeedAsModuleError, "bes_remaindeeproiq q_name目前只能为bes_remaindeeproiq"

                        for key_ins in instance_results[k].keys():
                            self.besRemainDeeproiqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesWinqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_WINQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besWinqData["results"] = []
        for j in range(len(dictlist)):
            self.besWinqData["results"].append(copy.deepcopy(self.besWinqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besWinqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_winq':
                            index = 0
                        else:
                            FeedAsModuleError, "bes_winq q_name目前只能为bes_winq"

                        for key_ins in instance_results[k].keys():
                            self.besWinqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                            print self.besWinqData["results"][j][key][index][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesWinqAdxData(self, dictlist, predictstubdata_path, temp_file):
        """BES_WINQ_ADX_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besWinqAdxData["results"] = []
        for j in range(len(dictlist)):
            self.besWinqAdxData["results"].append(copy.deepcopy(self.besWinqAdxData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besWinqAdxData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.besWinqAdxData["results"][j][key][k][key_ins] = \
                                    instance_results[k][key_ins]
                            print self.besWinqAdxData["results"][j][key][k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesRemarketqData(self, dictlist, predictstubdata_path, temp_file):
        """BES_REMARKETQ_MODEL"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besRemarketqData["results"] = []
        for j in range(len(dictlist)):
            self.besRemarketqData["results"].append(copy.deepcopy(self.besRemarketqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besRemarketqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_remarketq':
                            index = 0
                        else:
                            FeedAsModuleError, "bes_remarketq q_name目前只能为bes_remarketq"

                        for key_ins in instance_results[k].keys():
                            self.besRemarketqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                            print self.besRemarketqData["results"][j][key][index][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
 
    def upPredictorFeedNnqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feednnqData["results"] = []
        for j in range(len(dictlist)):
            self.feednnqData["results"].append(copy.deepcopy(self.feednnqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feednnqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feednn_q':
                            index = 0
                        else:
                            FeedAsModuleError, "feednnq q_name目前只能为feednn_q"

                        for key_ins in instance_results[k].keys():
                            self.feednnqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAsqEqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqData["results"] = []
        for j in range(len(dictlist)):
            self.feedasqData["results"].append(copy.deepcopy(self.feedasqeqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.feedasqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAsqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqData["results"] = []
        for j in range(len(dictlist)):
            self.feedasqData["results"].append(copy.deepcopy(self.feedasqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedasq q_name目前只能为feedasq"

                        for key_ins in instance_results[k].keys():
                            self.feedasqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path) 

    def upPredictorFeedmixAsqAndRoiqFormModelData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ ROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedmixasqroiqformmodelData["results"] = []
        for j in range(len(dictlist)):
            self.feedmixasqroiqformmodelData["results"].append(copy.deepcopy(self.feedmixasqroiqformmodelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedmixasqroiqformmodelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        elif q_name == 'feedroiq_dnn_form':
                            index = 1
                        else:
                            FeedAsModuleError("feedasq q_name目前只能为feedasq/feedroiq_dnn_form")

                        for key_ins in instance_results[k].keys():
                            self.feedmixasqroiqformmodelData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAsqAdModelData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqadmodelData["results"] = []
        for j in range(len(dictlist)):
            self.feedasqadmodelData["results"].append(copy.deepcopy(self.feedasqadmodelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqadmodelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        else:
                            FeedAsModuleError("feedasq q_name目前只能为feedasq")

                        for key_ins in instance_results[k].keys():
                            self.feedasqadmodelData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAsqAdModel2Data(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqadmodel2Data["results"] = []
        for j in range(len(dictlist)):
            self.feedasqadmodel2Data["results"].append(copy.deepcopy(self.feedasqadmodel2Data_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqadmodel2Data["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        else:
                            FeedAsModuleError("feedasq q_name目前只能为feedasq")

                        for key_ins in instance_results[k].keys():
                            self.feedasqadmodel2Data["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorFeedAsqAdImgModelData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqad_imgmodelData["results"] = []
        for j in range(len(dictlist)):
            self.feedasqad_imgmodelData["results"].append(copy.deepcopy(self.feedasqad_imgmodelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqad_imgmodelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        else:
                            FeedAsModuleError("feedasq q_name目前只能为feedasq")

                        for key_ins in instance_results[k].keys():
                            self.feedasqad_imgmodelData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAsqAdVideoModelData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedasqad_videomodelData["results"] = []
        for j in range(len(dictlist)):
            self.feedasqad_videomodelData["results"].append(copy.deepcopy(self.feedasqad_videomodelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedasqad_videomodelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq':
                            index = 0
                        else:
                            FeedAsModuleError("feedasq q_name目前只能为feedasq")

                        for key_ins in instance_results[k].keys():
                            self.feedasqad_videomodelData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVideofeedasqFeedeplayqData(self, dictlist, predictstubdata_path, temp_file):
        """设置videofeedasq_feedeplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.videofeedasq_feedeplayqData["results"] = []
        for j in range(len(dictlist)):
            self.videofeedasq_feedeplayqData["results"].append(copy.deepcopy(self.videofeedasq_feedeplayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.videofeedasq_feedeplayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.videofeedasq_feedeplayqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOnlyVideofeedasqData(self, dictlist, predictstubdata_path, temp_file):
        """设置only_videofeedasq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.only_videofeedasqData["results"] = []
        for j in range(len(dictlist)):
            self.only_videofeedasqData["results"].append(copy.deepcopy(self.only_videofeedasqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.only_videofeedasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videofeedasq':
                            index = 0
                        else:
                            FeedAsModuleError, "videofeedasq q_name目前只能为videofeedasq"

                        for key_ins in instance_results[k].keys():
                            self.only_videofeedasqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorSmallvideoasqEplayqData(self, dictlist, predictstubdata_path, temp_file):
        """设置smallvideoasq_eplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.smallvideoasq_eplayqData["results"] = []
        for j in range(len(dictlist)):
            self.smallvideoasq_eplayqData["results"].append(copy.deepcopy(self.smallvideoasq_eplayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.smallvideoasq_eplayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.smallvideoasq_eplayqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOnlySmallvideoasqData(self, dictlist, predictstubdata_path, temp_file):
        """设置only_smallvideoasq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.only_smallvideoasqData["results"] = []
        for j in range(len(dictlist)):
            self.only_smallvideoasqData["results"].append(copy.deepcopy(self.only_smallvideoasqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.only_smallvideoasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videofeedasq':
                            index = 0
                        else:
                            FeedAsModuleError, "videofeedasq q_name目前只能为videofeedasq"

                        for key_ins in instance_results[k].keys():
                            self.only_smallvideoasqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorSmallvideoasqAreaEplayqData(self, dictlist, predictstubdata_path, temp_file):
        """smallvideoasq_area_eplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.smallvideoasq_area_eplayqData["results"] = []
        for j in range(len(dictlist)):
            self.smallvideoasq_area_eplayqData["results"].append(copy.deepcopy(self.smallvideoasq_area_eplayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.smallvideoasq_area_eplayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.smallvideoasq_area_eplayqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOnlySmallvideoasqAreaData(self, dictlist, predictstubdata_path, temp_file):
        """onlysmallvideoasq_area值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.onlysmallvideoasq_areaData["results"] = []
        for j in range(len(dictlist)):
            self.onlysmallvideoasq_areaData["results"].append(copy.deepcopy(self.onlysmallvideoasq_areaData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.onlysmallvideoasq_areaData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']

                        for key_ins in instance_results[k].keys():
                            self.onlysmallvideoasq_areaData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorVideofeedasqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.videofeedasqData["results"] = []
        for j in range(len(dictlist)):
            self.videofeedasqData["results"].append(copy.deepcopy(self.videofeedasqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.videofeedasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videofeedasq':
                            index = 0
                        else:
                            FeedAsModuleError, "videofeedasq q_name目前只能为videofeedasq"

                        for key_ins in instance_results[k].keys():
                            self.videofeedasqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeduserqData["results"] = []
        for j in range(len(dictlist)):
            self.feeduserqData["results"].append(copy.deepcopy(self.feeduserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeduserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeduserq':
                            index = 0
                        else:
                            FeedAsModuleError, "feeduserq q_name目前只能为feeduserq"

                        for key_ins in instance_results[k].keys():
                            self.feeduserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedUserqxData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeduserqxData["results"] = []
        for j in range(len(dictlist)):
            self.feeduserqxData["results"].append(copy.deepcopy(self.feeduserqxData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeduserqxData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeduserqx':
                            index = 0
                        else:
                            FeedAsModuleError, "feeduserqx q_name目前只能为feeduserqx"

                        for key_ins in instance_results[k].keys():
                            self.feeduserqxData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedUserqhcData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeduserqhcData["results"] = []
        for j in range(len(dictlist)):
            self.feeduserqhcData["results"].append(copy.deepcopy(self.feeduserqhcData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeduserqhcData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeduserqhc':
                            index = 0
                        else:
                            FeedAsModuleError, "feeduserqhc q_name目前只能为feeduserqhc"
                        for key_ins in instance_results[k].keys():
                            self.feeduserqhcData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedUserqrewardvideoData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeduserqrewardvideoData["results"] = []
        for j in range(len(dictlist)):
            self.feeduserqrewardvideoData["results"].append(copy.deepcopy(self.feeduserqrewardvideoData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeduserqrewardvideoData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeduserqrewardvideo':
                            index = 0
                        else:
                            FeedAsModuleError, "feeduserqrewardvideo q_name目前只能为feeduserqrewardvideo"
                        for key_ins in instance_results[k].keys():
                            self.feeduserqrewardvideoData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
    
    def upPredictorRewardvideoctrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.rewardvideoctrqData["results"] = []
        for j in range(len(dictlist)):
            self.rewardvideoctrqData["results"].append(copy.deepcopy(self.rewardvideoctrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.rewardvideoctrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'rewardvideoctrq':
                            index = 0
                        else:
                            FeedAsModuleError, "rewardvideoctrq q_name目前只能为rewardvideoctrq"
                        for key_ins in instance_results[k].keys():
                            self.rewardvideoctrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorRewardvideocvrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.rewardvideocvrqData["results"] = []
        for j in range(len(dictlist)):
            self.rewardvideocvrqData["results"].append(copy.deepcopy(self.rewardvideocvrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.rewardvideocvrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'rewardvideocvrq':
                            index = 0
                        else:
                            FeedAsModuleError, "rewardvideocvrq q_name目前只能为rewardvideocvrq"
                        for key_ins in instance_results[k].keys():
                            self.rewardvideocvrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorRewardvideoroiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.rewardvideoroiqData["results"] = []
        for j in range(len(dictlist)):
            self.rewardvideoroiqData["results"].append(copy.deepcopy(self.rewardvideoroiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.rewardvideoroiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'rewardvideoroiq':
                            index = 0
                        else:
                            FeedAsModuleError, "rewardvideoroiq q_name目前只能为rewardvideoroiq"
                        for key_ins in instance_results[k].keys():
                            self.rewardvideoroiqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedAnnqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedannqData["results"] = []
        for j in range(len(dictlist)):
            self.feedannqData["results"].append(copy.deepcopy(self.feedannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedannq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedannq q_name目前只能为feedannq"

                        for key_ins in instance_results[k].keys():
                            self.feedannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedinterestqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDINTERESTQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedinterestqData["results"] = []
        for j in range(len(dictlist)):
            self.feedinterestqData["results"].append(copy.deepcopy(self.feedinterestqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedinterestqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedinterestq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedinterestq q_name目前只能为feedinterestq"
                        for key_ins in instance_results[k].keys():
                            self.feedinterestqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorDeeproiUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED DEEPROIUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.deeproiuserqData["results"] = []
        for j in range(len(dictlist)):
            self.deeproiuserqData["results"].append(copy.deepcopy(self.deeproiuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.deeproiuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError, "q_name 字段没有设置"
                        q_name = instance_results[k]['q_name']
                        if q_name == 'deeproiuserq':
                            index = 0
                        else:
                            FeedAsModuleError, "deeproiuserq q_name目前只能为deeproiuserq"
                        for key_ins in instance_results[k].keys():
                            self.deeproiuserqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upExamqData(self, dictlist, predictstubdata_path, temp_file):
        """
        upExamqData
        """
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.examqData["results"] = []
        for j in range(len(dictlist)):
            self.examqData["results"].append(copy.deepcopy(self.examqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.examqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise "q_name 字段没有设置"
                        q_name = instance_results[k]['q_name']
                        if q_name == 'examq':
                            index = 0
                        else:
                            FeedAsModuleError, "examqData q_name目前只能为 feedqueryq"
                        for key_ins in instance_results[k].keys():
                            self.examqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorDssmQueryData(self, dictlist, predictstubdata_path, temp_file):
        """
        upPredictorDssmQueryData
        """
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.dssmQueryData["results"] = []
        for j in range(len(dictlist)):
            self.dssmQueryData["results"].append(copy.deepcopy(self.dssmQueryData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.dssmQueryData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise "q_name 字段没有设置"
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedqueryq':
                            index = 0
                        else:
                            FeedAsModuleError, "dssmQueryData q_name目前只能为 feedqueryq"
                        for key_ins in instance_results[k].keys():
                            self.dssmQueryData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorDislikeUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED DEEPROIUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.dislikeuserqData["results"] = []
        for j in range(len(dictlist)):
            self.dislikeuserqData["results"].append(copy.deepcopy(self.dislikeuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.dislikeuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError, "q_name 字段没有设置"
                        q_name = instance_results[k]['q_name']
                        if q_name == 'dislikeuserq':
                            index = 0
                        else:
                            FeedAsModuleError, "dislikeuserq q_name目前只能为dislikeuserq"
                        for key_ins in instance_results[k].keys():
                            self.dislikeuserqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError, "key %s in results 不在字典中" % key
        self.saveToFile(predictstubdata_path)

    def upPredictorInfor_titleqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED DEEPROIUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.infor_titleqData["results"] = []
        for j in range(len(dictlist)):
            self.infor_titleqData["results"].append(copy.deepcopy(self.infor_titleqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.infor_titleqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'infor_titleq':
                            index = 0
                        else:
                            FeedAsModuleError, "infor_titleq q_name目前只能为infor_titleq"
                        for key_ins in instance_results[k].keys():
                            self.infor_titleqData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOcpcUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED OCPCUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ocpcuserqData["results"] = []
        for j in range(len(dictlist)):
            self.ocpcuserqData["results"].append(copy.deepcopy(self.ocpcuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ocpcuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'ocpcuserq':
                            index = 0
                        else:
                            FeedAsModuleError, "ocpcuserq q_name目前只能为ocpcuserq"
                        for key_ins in instance_results[k].keys():
                            self.ocpcuserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorImageUserqvData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED IMAGEUSERQV值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.imageuserqvData["results"] = []
        for j in range(len(dictlist)):
            self.imageuserqvData["results"].append(copy.deepcopy(self.imageuserqvData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.imageuserqvData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddnnimageqv':
                            index = 0
                        else:
                            FeedAsModuleError, "imageuserqv q_name目前只能为feeddnnimageqv"
                        for key_ins in instance_results[k].keys():
                            self.imageuserqvData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedUnifySortqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED UNIFY SORTQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedunifysortqData["results"] = []
        for j in range(len(dictlist)):
            self.feedunifysortqData["results"].append(copy.deepcopy(self.feedunifysortqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedunifysortqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedunifysortq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedunifysortq q_name目前只能为feedunifysortq"
                        for key_ins in instance_results[k].keys():
                            self.feedunifysortqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorCreditImageUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED IMAGEUSERQCREDIT值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.credit_imageuserqData["results"] = []
        for j in range(len(dictlist)):
            self.credit_imageuserqData["results"].append(copy.deepcopy(self.credit_imageuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.credit_imageuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'credit_feeddnnimageq':
                            index = 0
                        else:
                            FeedAsModuleError, "credit imageuserq q_name目前只能为credit_feeddnnimageq"
                        for key_ins in instance_results[k].keys():
                            self.credit_imageuserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorImageUserq_smallData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED IMAGEUSERQ_SMALL值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.imageuserq_smallData["results"] = []
        for j in range(len(dictlist)):
            self.imageuserq_smallData["results"].append(copy.deepcopy(self.imageuserq_smallData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.imageuserq_smallData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddnnimageq_small':
                            index = 0
                        else:
                            FeedAsModuleError, "imageuserq_small q_name目前只能为feeddnnimageq_small"
                        for key_ins in instance_results[k].keys():
                            self.imageuserq_smallData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorImageUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED IMAGEUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.imageuserqData["results"] = []
        for j in range(len(dictlist)):
            self.imageuserqData["results"].append(copy.deepcopy(self.imageuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.imageuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddnnimageq':
                            index = 0
                        else:
                            FeedAsModuleError, "imageuserq q_name目前只能为feeddnnimageq"
                        for key_ins in instance_results[k].keys():
                            self.imageuserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedDeeproiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED DEEPROIQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeddeeproiqData["results"] = []
        for j in range(len(dictlist)):
            self.feeddeeproiqData["results"].append(copy.deepcopy(self.feeddeeproiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeddeeproiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddeeproiq':
                            index = 0
                        else:
                            FeedAsModuleError, "bsdeeproiq q_name目前只能为feeddeeproiq"
                        for key_ins in instance_results[k].keys():
                            self.feeddeeproiqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorMtqEplayData(self, dictlist, predictstubdata_path, temp_file):
        """设置MTQ EPLAY值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.mtqeplayData["results"] = []
        for j in range(len(dictlist)):
            self.mtqeplayData["results"].append(copy.deepcopy(self.mtqeplayData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.mtqeplayData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'mtq_eplay':
                            index = 0
                        else:
                            FeedAsModuleError, "mtq eplay q_name目前只能为mtq_eplay"
                        for key_ins in instance_results[k].keys():
                            self.mtqeplayData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorRoiUserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED ROIUSERQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.roiuserqData["results"] = []
        for j in range(len(dictlist)):
            self.roiuserqData["results"].append(copy.deepcopy(self.roiuserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.roiuserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiuserq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedroiuserq q_name目前只能为feedroiuserq"
                        for key_ins in instance_results[k].keys():
                            self.roiuserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVerroinnqData(self, dictlist, predictstubdata_path, temp_file):
        """设置Ver ROINNQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.verroinnqData["results"] = []
        for j in range(len(dictlist)):
            self.verroinnqData["results"].append(copy.deepcopy(self.verroinnqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.verroinnqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'verroinnq':
                            index = 0
                        else:
                            FeedAsModuleError, "verroinnq q_name目前只能为verroinnq"
                        for key_ins in instance_results[k].keys():
                            self.verroinnqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置besannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besannqData["results"] = []
        for j in range(len(dictlist)):
            self.besannqData["results"].append(copy.deepcopy(self.besannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'besannq':
                            index = 0
                        else:
                            FeedAsModuleError, "besannq q_name目前只能为besannq"
                        for key_ins in instance_results[k].keys():
                            self.besannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
    
    def upPredictorVideofeedannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置videofeedannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.videofeedannqData["results"] = []
        for j in range(len(dictlist)):
            self.videofeedannqData["results"].append(copy.deepcopy(self.videofeedannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.videofeedannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videofeedannq':
                            index = 0
                        else:
                            FeedAsModuleError, "videofeedannq q_name目前只能为videofeedannq"
                        for key_ins in instance_results[k].keys():
                            self.videofeedannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesnovelannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置besnovelannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besnovelannqData["results"] = []
        for j in range(len(dictlist)):
            self.besnovelannqData["results"].append(copy.deepcopy(self.besnovelannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besnovelannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'besnovelannq':
                            index = 0
                        else:
                            FeedAsModuleError, "besnovelannq q_name目前只能为besnovelannq"
                        for key_ins in instance_results[k].keys():
                            self.besnovelannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVernovelannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置vernovelannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.vernovelannqData["results"] = []
        for j in range(len(dictlist)):
            self.vernovelannqData["results"].append(copy.deepcopy(self.vernovelannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.vernovelannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'vernovelannq':
                            index = 0
                        else:
                            FeedAsModuleError, "vernovelannq q_name目前只能为vernovelannq"
                        for key_ins in instance_results[k].keys():
                            self.vernovelannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorTiebaannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置tiebaannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.tiebaannqData["results"] = []
        for j in range(len(dictlist)):
            self.tiebaannqData["results"].append(copy.deepcopy(self.tiebaannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.tiebaannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'tiebaannq':
                            index = 0
                        else:
                            FeedAsModuleError, "tiebaannq q_name目前只能为tiebaannq"
                        for key_ins in instance_results[k].keys():
                            self.tiebaannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorTbctcvruserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置tbctcvruserq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.tbctcvruserqData["results"] = []
        for j in range(len(dictlist)):
            self.tbctcvruserqData["results"].append(copy.deepcopy(self.tbctcvruserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.tbctcvruserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'tbctcvruserq':
                            index = 0
                        else:
                            FeedAsModuleError, "tbctcvruserq q_name目前只能为tbctcvruserq"
                        for key_ins in instance_results[k].keys():
                            self.tbctcvruserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVerctcvruserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置verctcvruserq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.verctcvruserqData["results"] = []
        for j in range(len(dictlist)):
            self.verctcvruserqData["results"].append(copy.deepcopy(self.verctcvruserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.verctcvruserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'verctcvruserq':
                            index = 0
                        else:
                            FeedAsModuleError, "verctcvruserq q_name目前只能为verctcvruserq"
                        for key_ins in instance_results[k].keys():
                            self.verctcvruserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorAbacusverctcvruserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置abacus_verctcvruserq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.abacus_verctcvruserqData["results"] = []
        for j in range(len(dictlist)):
            self.abacus_verctcvruserqData["results"].append(copy.deepcopy(self.abacus_verctcvruserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.abacus_verctcvruserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'abacus_verctcvruserq':
                            index = 0
                        else:
                            FeedAsModuleError, "abacus_verctcvruserq q_name目前只能为abacus_verctcvruserq"
                        for key_ins in instance_results[k].keys():
                            self.abacus_verctcvruserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesctcvruserqData(self, dictlist, predictstubdata_path, temp_file):
        """设置besctcvruserq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besctcvruserqData["results"] = []
        for j in range(len(dictlist)):
            self.besctcvruserqData["results"].append(copy.deepcopy(self.besctcvruserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besctcvruserqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'besctcvruserq':
                            index = 0
                        else:
                            FeedAsModuleError, "besctcvruserq q_name目前只能为besctcvruserq"
                        for key_ins in instance_results[k].keys():
                            self.besctcvruserqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesscvrannqData(self, dictlist, predictstubdata_path, temp_file):
        """设置besscvrannq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.besscvrannqData["results"] = []
        for j in range(len(dictlist)):
            self.besscvrannqData["results"].append(copy.deepcopy(self.besscvrannqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.besscvrannqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'besscvrannq':
                            index = 0
                        else:
                            FeedAsModuleError, "besscvrannq q_name目前只能为besscvrannq"
                        for key_ins in instance_results[k].keys():
                            self.besscvrannqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedSimqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED SIMQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedsimqData["results"] = []
        for j in range(len(dictlist)):
            self.feedsimqData["results"].append(copy.deepcopy(self.feeduserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedsimqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedsimq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedsimq q_name目前只能为feedsimq"

                        for key_ins in instance_results[k].keys():
                            self.feedsimqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedRelqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED RELQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedrelqData["results"] = []
        for j in range(len(dictlist)):
            self.feedrelqData["results"].append(copy.deepcopy(self.feeduserqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedrelqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedrelq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedrelq q_name目前只能为feedrelq"

                        for key_ins in instance_results[k].keys():
                            self.feedrelqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorFeedtbqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDTBQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedtbqData["results"] = []
        for j in range(len(dictlist)):
            self.feedtbqData["results"].append(copy.deepcopy(self.feedtbqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedtbqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'gxyfeedtbq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedtbq q_name目前只能为gxyfeedtbq"

                        for key_ins in instance_results[k].keys():
                            self.feedtbqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorGxyfeedtbappqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDTBQDNN值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.gxyfeedtbappqData["results"] = []
        for j in range(len(dictlist)):
            self.gxyfeedtbappqData["results"].append(copy.deepcopy(self.gxyfeedtbappqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.gxyfeedtbappqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedtbqdnn':
                            index = 0
                        else:
                            FeedAsModuleError, "gxyfeedtbappq q_name目前只能为gxyfeedtbappq"

                        for key_ins in instance_results[k].keys():
                            self.gxyfeedtbappqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorFeedhcqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDHCQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedhcqData["results"] = []
        for j in range(len(dictlist)):
            self.feedhcqData["results"].append(copy.deepcopy(self.feedhcqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedhcqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedhcq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedhcq q_name目前只能为feedhcq"

                        for key_ins in instance_results[k].keys():
                            self.feedhcqData["results"][j][key][index][key_ins] = \
                                    instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVideofeedctrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置videofeedctrq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.videofeedctrqData["results"] = []
        for j in range(len(dictlist)):
            self.videofeedctrqData["results"].append(copy.deepcopy(self.videofeedctrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.videofeedctrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'videofeedctrq':
                            index = 0
                        else:
                            FeedAsModuleError, "videofeedctrq q_name目前只能为videofeedctrq"

                        for key_ins in instance_results[k].keys():
                            self.videofeedctrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedcloseqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedcloseq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedcloseqData["results"] = []
        for j in range(len(dictlist)):
            self.feedcloseqData["results"].append(copy.deepcopy(self.feedcloseqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedcloseqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedcloseq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedcloseq q_name目前只能为feedcloseq"

                        for key_ins in instance_results[k].keys():
                            self.feedcloseqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVcnovelcvrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置vc_novelcvrq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.vcnovelcvrqData["results"] = []
        for j in range(len(dictlist)):
            self.vcnovelcvrqData["results"].append(copy.deepcopy(self.vcnovelcvrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.vcnovelcvrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'vc_novelcvrq':
                            index = 0
                        else:
                            FeedAsModuleError, "vc_novelcvrq q_name目前只能为slideq"
                        for key_ins in instance_results[k].keys():
                            self.vcnovelcvrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVcrewardcvrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置vc_rewardcvrq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.vcrewardcvrqData["results"] = []
        for j in range(len(dictlist)):
            self.vcrewardcvrqData["results"].append(copy.deepcopy(self.vcrewardcvrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.vcrewardcvrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'vc_rewardcvrq':
                            index = 0
                        else:
                            FeedAsModuleError, "vc_rewardcvrq q_name目前只能为slideq"
                        for key_ins in instance_results[k].keys():
                            self.vcrewardcvrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorVctbcvrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置vc_tbcvrq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.vctbcvrqData["results"] = []
        for j in range(len(dictlist)):
            self.vctbcvrqData["results"].append(copy.deepcopy(self.vctbcvrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.vctbcvrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'vc_tbcvrq':
                            index = 0
                        else:
                            FeedAsModuleError, "vc_tbcvrq q_name目前只能为slideq"
                        for key_ins in instance_results[k].keys():
                            self.vctbcvrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorSlideqData(self, dictlist, predictstubdata_path, temp_file):
        """设置slideq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.slideqData["results"] = []
        for j in range(len(dictlist)):
            self.slideqData["results"].append(copy.deepcopy(self.slideqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.slideqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'slideq':
                            index = 0
                        else:
                            FeedAsModuleError, "slideq q_name目前只能为slideq"

                        for key_ins in instance_results[k].keys():
                            self.slideqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedbesqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedbesq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbesqData["results"] = []
        for j in range(len(dictlist)):
            self.feedbesqData["results"].append(copy.deepcopy(self.feedbesqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbesqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedbesq q_name目前只能为feedbesq"

                        for key_ins in instance_results[k].keys():
                            self.feedbesqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedbeslqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedbeslq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedbeslqData["results"] = []
        for j in range(len(dictlist)):
            self.feedbeslqData["results"].append(copy.deepcopy(self.feedbeslqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedbeslqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedbesq_lq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedbesq_lq q_name目前只能为feedbesq_lq"

                        for key_ins in instance_results[k].keys():
                            self.feedbeslqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)



    def upPredictorFeeddnnbesqgpuData(self, dictlist, predictstubdata_path, temp_file):
        """设置feeddnnbesq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeddnnbesqgpuData["results"] = []
        for j in range(len(dictlist)):
            self.feeddnnbesqgpuData["results"].append(copy.deepcopy(self.feeddnnbesqgpuData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeddnnbesqgpuData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddnnbesqgpu':
                            index = 0
                        else:
                            FeedAsModuleError, "feeddnnbesqgpu q_name目前只能为feeddngpunbesq"

                        for key_ins in instance_results[k].keys():
                            self.feeddnnbesqgpuData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)


    def upPredictorFeeddnnbesqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feeddnnbesq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feeddnnbesqData["results"] = []
        for j in range(len(dictlist)):
            self.feeddnnbesqData["results"].append(copy.deepcopy(self.feeddnnbesqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feeddnnbesqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feeddnnbesq':
                            index = 0
                        else:
                            FeedAsModuleError, "feeddnnbesq q_name目前只能为feeddnnbesq"

                        for key_ins in instance_results[k].keys():
                            self.feeddnnbesqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedimageqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedimageq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedimageqData["results"] = []
        for j in range(len(dictlist)):
            self.feedimageqData["results"].append(copy.deepcopy(self.feedimageqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedimageqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedimageq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedimageq q_name目前只能为feedimageq"

                        for key_ins in instance_results[k].keys():
                            self.feedimageqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedscvrqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedscvrq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedscvrqData["results"] = []
        for j in range(len(dictlist)):
            self.feedscvrqData["results"].append(copy.deepcopy(self.feedscvrqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedscvrqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedscvrq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedscvrq q_name目前只能为feedscvrq"

                        for key_ins in instance_results[k].keys():
                            self.feedscvrqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedeplayqData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedeplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedeplayqData["results"] = []
        for j in range(len(dictlist)):
            self.feedeplayqData["results"].append(copy.deepcopy(self.feedeplayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedeplayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedeplayq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedeplayq q_name目前只能为feedeplayq"

                        for key_ins in instance_results[k].keys():
                            self.feedeplayqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedeplayqAutoData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedeplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedeplayqAutoData["results"] = []
        for j in range(len(dictlist)):
            self.feedeplayqAutoData["results"].append(copy.deepcopy(self.feedeplayqAutoData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedeplayqAutoData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedeplayq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedeplayq q_name目前只能为feedeplayq"

                        for key_ins in instance_results[k].keys():
                            self.feedeplayqAutoData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedeplayqNonautoData(self, dictlist, predictstubdata_path, temp_file):
        """设置feedeplayq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedeplayqNonautoData["results"] = []
        for j in range(len(dictlist)):
            self.feedeplayqNonautoData["results"].append(copy.deepcopy(self.feedeplayqNonautoData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedeplayqNonautoData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedeplayq':
                            index = 0
                        else:
                            FeedAsModuleError, "feedeplayq q_name目前只能为feedeplayq"

                        for key_ins in instance_results[k].keys():
                            self.feedeplayqNonautoData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorEplayconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置eplay_convq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.eplayconvqData["results"] = []
        for j in range(len(dictlist)):
            self.eplayconvqData["results"].append(copy.deepcopy(self.eplayconvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.eplayconvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'eplay_convq':
                            index = 0
                        else:
                            raise FeedAsModuleError("eplay_convq q_name目前只能为eplay_convq")

                        for key_ins in instance_results[k].keys():
                            self.eplayconvqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorceplayqEplayconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置ceplayq_eplay_convq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ceplayqEplayconvqData["results"] = []
        for j in range(len(dictlist)):
            self.ceplayqEplayconvqData["results"].append(copy.deepcopy(self.ceplayqEplayconvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ceplayqEplayconvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        for key_ins in instance_results[k].keys():
                            self.ceplayqEplayconvqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)
    
    def upPredictorverticalCeplayqEplayconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置vertical_eplay_convq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.verticalCeplayqEplayconvqData["results"] = []
        for j in range(len(dictlist)):
            self.verticalCeplayqEplayconvqData["results"].append(copy.deepcopy(self.verticalCeplayqEplayconvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.verticalCeplayqEplayconvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        for key_ins in instance_results[k].keys():
                            self.verticalCeplayqEplayconvqData["results"][j][key][k][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorAsqUserModelData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED CTRQ值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.asqusermodelData["results"] = []
        for j in range(len(dictlist)):
            self.asqusermodelData["results"].append(copy.deepcopy(self.asqusermodelData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.asqusermodelData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq_user_model':
                            index = 0
                        else:
                            FeedAsModuleError, "feedasq_user_model q_name目前只能为feedasq_user_model"

                        for key_ins in instance_results[k].keys():
                            self.asqusermodelData["results"][j][key][index][key_ins]= instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorProqData(self, dictlist, predictstubdata_path, temp_file):
        """设置proq值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.proqData["results"] = []
        for j in range(len(dictlist)):
            self.proqData["results"].append(copy.deepcopy(self.proqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.proqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'proq':
                            index = 0
                        else:
                            FeedAsModuleError, "proq q_name目前只能为proq"

                        for key_ins in instance_results[k].keys():
                            self.proqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOcpmRoiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED ROIQ for ocpm only值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ocpmroiqData["results"] = []
        for j in range(len(dictlist)):
            self.ocpmroiqData["results"].append(copy.deepcopy(self.roiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ocpmroiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError( "q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedroiq_ocpm':
                            index = 0
                        else:
                            FeedAsModuleError, "roiq q_name目前只能为roiq"

                        for key_ins in instance_results[k].keys():
                            self.ocpmroiqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError( "key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorOcpmAsqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEED Asq for ocpm only值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ocpmasqData["results"] = []
        for j in range(len(dictlist)):
            self.ocpmasqData["results"].append(copy.deepcopy(self.ocpmasqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ocpmasqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedasq_ocpm':
                            index = 0
                        else:
                            FeedAsModuleError, "asq q_name目前只能为feedasq_ocpm"

                        for key_ins in instance_results[k].keys():
                            self.ocpmasqData["results"][j][key][index][key_ins]= \
                            instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorPreconvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置PRECONVQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.preconvqData["results"] = []
        for j in range(len(dictlist)):
            self.preconvqData["results"].append(copy.deepcopy(self.preconvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.preconvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'preconvq':
                            index = 0
                        else:
                            raise FeedAsModuleError("preconvq q_name目前只能为preconvq")

                        for key_ins in instance_results[k].keys():
                            self.preconvqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorReachqData(self, dictlist, predictstubdata_path, temp_file):
        """设置REACHQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.reachqData["results"] = []
        for j in range(len(dictlist)):
            self.reachqData["results"].append(copy.deepcopy(self.reachqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.reachqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'reachq':
                            index = 0
                        else:
                            raise FeedAsModuleError("reachq q_name目前只能为reachq")

                        for key_ins in instance_results[k].keys():
                            self.reachqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedpayqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDPAYQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedpayqData["results"] = []
        for j in range(len(dictlist)):
            self.feedpayqData["results"].append(copy.deepcopy(self.feedpayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedpayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpayq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedpayq q_name目前只能为feedpayq")

                        for key_ins in instance_results[k].keys():
                            self.feedpayqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesAssistqData(self, dictlist, predictstubdata_path, temp_file):
        """设置BESASSISTQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.bes_assistqData["results"] = []
        for j in range(len(dictlist)):
            self.bes_assistqData["results"].append(copy.deepcopy(self.bes_assistqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.bes_assistqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_assistq':
                            index = 0
                        else:
                            raise FeedAsModuleError("bes_assistq q_name目前只能为bes_assistq")

                        for key_ins in instance_results[k].keys():
                            self.bes_assistqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorBesAssistqResourceInfoData(self, dictlist, predictstubdata_path, temp_file):
        """add resource_info"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.bes_assistqData["resource_info"] = {}
        if "module_name" in dictlist:
            self.bes_assistqData["resource_info"]["module_name"] = str(dictlist["module_name"])
        if "gfq_pv_info" in dictlist:
            if "checkpoint_name" not in dictlist["gfq_pv_info"] or "value" not in dictlist["gfq_pv_info"]:
                raise FeedAsModuleError("gfq_pv_info not set checkpoint_name value")
            self.bes_assistqData["resource_info"]["gfq_pv_info"] = copy.deepcopy(dictlist["gfq_pv_info"])
        if "predictor_cputm_info" in dictlist:
            if "checkpoint_name" not in dictlist["predictor_cputm_info"]\
                or "value" not in dictlist["predictor_cputm_info"]:
                raise FeedAsModuleError("predictor_cputm_info not set checkpoint_name value")
            self.bes_assistqData["resource_info"]["predictor_cputm_info"] = \
                copy.deepcopy(dictlist["predictor_cputm_info"])
        if "xbox_key_info" in dictlist:
            self.bes_assistqData["resource_info"]["xbox_key_info"] = []
            for j in range(len(dictlist["xbox_key_info"])):
                item = dictlist["xbox_key_info"][j]
                if "checkpoint_name" not in item or  "value" not in item:
                    raise FeedAsModuleError("xbox_key_info not set checkpoint_name value")
                self.bes_assistqData["resource_info"]["xbox_key_info"].append(item)
        self.saveToFile(predictstubdata_path)

    def upPredictorNewBesAssistqData(self, dictlist, predictstubdata_path, temp_file):
        """设置NEW BESASSISTQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.new_besassistqData["results"] = []
        for j in range(len(dictlist)):
            self.new_besassistqData["results"].append(copy.deepcopy(self.new_besassistqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.new_besassistqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'new_besassistq':
                            index = 0
                        else:
                            raise FeedAsModuleError("new_besassistq q_name目前只能为new_besassistq")

                        for key_ins in instance_results[k].keys():
                            self.new_besassistqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorNewBesAssistqResourceInfoData(self, dictlist, predictstubdata_path, temp_file):
        """add resource_info"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.new_besassistqData["resource_info"] = {}
        if "module_name" in dictlist:
            self.new_besassistqData["resource_info"]["module_name"] = str(dictlist["module_name"])
        if "gfq_pv_info" in dictlist:
            if "checkpoint_name" not in dictlist["gfq_pv_info"] or "value" not in dictlist["gfq_pv_info"]:
                raise FeedAsModuleError("gfq_pv_info not set checkpoint_name value")
            self.new_besassistqData["resource_info"]["gfq_pv_info"] = copy.deepcopy(dictlist["gfq_pv_info"])
        if "predictor_cputm_info" in dictlist:
            if "checkpoint_name" not in dictlist["predictor_cputm_info"]\
                or "value" not in dictlist["predictor_cputm_info"]:
                raise FeedAsModuleError("predictor_cputm_info not set checkpoint_name value")
            self.new_besassistqData["resource_info"]["predictor_cputm_info"] = \
                    copy.deepcopy(dictlist["predictor_cputm_info"])
        if "xbox_key_info" in dictlist:
            self.new_besassistqData["resource_info"]["xbox_key_info"] = []
            for j in range(len(dictlist["xbox_key_info"])):
                item = dictlist["xbox_key_info"][j]
                if "checkpoint_name" not in item or  "value" not in item:
                    raise FeedAsModuleError("xbox_key_info not set checkpoint_name value")
                self.new_besassistqData["resource_info"]["xbox_key_info"].append(item)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedcpcPvAssistqData(self, dictlist, predictstubdata_path, temp_file):
        """设置 feedcpc pv assistq 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedcpc_pv_assistqData["results"] = []
        for j in range(len(dictlist)):
            self.feedcpc_pv_assistqData["results"].append(copy.deepcopy(self.feedcpc_pv_assistqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedcpc_pv_assistqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedcpc_pv_assistq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedcpc_pv_assistq q_name目前只能为feedcpc_pv_assistq")

                        for key_ins in instance_results[k].keys():
                            self.feedcpc_pv_assistqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    
    def upPredictorBesAssistq1Data(self, dictlist, predictstubdata_path, temp_file):
        """设置BESASSISTQ1 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.bes_assistq1Data["results"] = []
        for j in range(len(dictlist)):
            self.bes_assistq1Data["results"].append(copy.deepcopy(self.bes_assistq1Data_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.bes_assistq1Data["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'bes_assistq1':
                            index = 0
                        else:
                            raise FeedAsModuleError("bes_assistq1 q_name目前只能为bes_assistq1")

                        for key_ins in instance_results[k].keys():
                            self.bes_assistq1Data["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedecommpayqData(self, dictlist, predictstubdata_path, temp_file):
        """设置FEEDECOMMPAYQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedecommpayqData["results"] = []
        for j in range(len(dictlist)):
            self.feedecommpayqData["results"].append(copy.deepcopy(self.feedecommpayqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedecommpayqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedecommpayq':
                            index = 0
                        else:
                            raise FeedAsModuleError("feedecommpayq q_name目前只能为feedecommpayq")
                        for key_ins in instance_results[k].keys():
                            self.feedecommpayqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorK12flqData(self, dictlist, predictstubdata_path, temp_file):
        """设置k12flq 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.k12flqData["results"] = []
        for j in range(len(dictlist)):
            self.k12flqData["results"].append(copy.deepcopy(self.k12flqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.k12flqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'k12flq':
                            index = 0
                        else:
                            raise FeedAsModuleError("k12flq q_name目前只能为k12flq")
                        for key_ins in instance_results[k].keys():
                            self.k12flqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorFeedpayroiqData(self, dictlist, predictstubdata_path, temp_file):
        """设置 FEEDPAYROIQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.feedpayroiqData["results"] = []
        for j in range(len(dictlist)):
            self.feedpayroiqData["results"].append(copy.deepcopy(self.feedpayroiqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.feedpayroiqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'feedpayroiq':
                            index = 0
                        elif q_name == 'game_shallowq':
                            index = 1
                        elif q_name == 'game_deepq':
                            index = 2
                        else:
                            raise FeedAsModuleError("feedpayroiq q_name should in: "\
                                                    "feedpayroiq, game_shallowq, game_deepq")
                        for key_ins in instance_results[k].keys():
                            self.feedpayroiqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorLtvqData(self, dictlist, predictstubdata_path, temp_file):
        """设置 LTVQ 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ltvqData["results"] = []
        for j in range(len(dictlist)):
            self.ltvqData["results"].append(copy.deepcopy(self.ltvqData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ltvqData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'ltvq':
                            index = 0
                        else:
                            raise FeedAsModuleError("ltvq q_name目前只能为 ltvq")
                        for key_ins in instance_results[k].keys():
                            self.ltvqData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def upPredictorLtvqMultiClassData(self, dictlist, predictstubdata_path, temp_file):
        """设置 LTVQ_MULTI_CLASS 值"""
        """传入的dictlist为results层级信息"""
        if self.loadFromFile(predictstubdata_path, temp_file) == False:
            return False
        self.ltvqMultiClassData["results"] = []
        for j in range(len(dictlist)):
            self.ltvqMultiClassData["results"].append(copy.deepcopy(self.ltvqMultiClassData_base))
            for key in dictlist[j].keys():
                if key == 'instance_error_no':
                    self.ltvqMultiClassData["results"][j][key]=dictlist[j][key]
                elif key == 'instance_results':
                    instance_results = dictlist[j][key]
                    for k in range(len(instance_results)):
                        isexist = 'q_name' in instance_results[k]
                        if isexist == False:
                            raise FeedAsModuleError("q_name 字段没有设置")
                        q_name = instance_results[k]['q_name']
                        if q_name == 'ltvq_multi_class':
                            index = 0
                        else:
                            raise FeedAsModuleError("ltvq_multi_class q_name目前只能为 ltvq_multi_class")
                        for key_ins in instance_results[k].keys():
                            self.ltvqMultiClassData["results"][j][key][index][key_ins] = \
                                instance_results[k][key_ins]
                else:
                    raise FeedAsModuleError("key %s in results 不在字典中" % key)
        self.saveToFile(predictstubdata_path)

    def loadFromFile(self, predictstubdata_path, temp_file):
        """predictstubdata_path表示桩文件路径， temp_file表示中间文件"""
        if os.path.isfile(predictstubdata_path):
            lines = open(predictstubdata_path, 'r').readlines()#.split('\n')
            for line in lines:
                item  = line.split('\t')
                if len(item) != 2:
                    return False
                if item[0] == "/intentq/wise/ctr":
                    try:
                        savefile = file(temp_file + ".intentq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".intentq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/asq/user_model_pdd":
                    try:
                        savefile = file(temp_file + ".feed", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feed", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedxq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedxq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedxq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedepvq/wise/pvr":
                    try:
                        savefile = file(temp_file + ".epvq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".epvq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedusq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedusq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedusq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq_labelmodel_convert/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedroiq_labelmodel_convert", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_labelmodel_convert", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq_labelmodel_delay/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedroiq_labelmodel_delay", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_labelmodel_delay", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedclkq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedclkq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedclkq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feeddislikeq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feeddislikeq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeddislikeq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/wnsepvq/wns/predict":
                    try:
                        savefile = file(temp_file + ".wnsepvq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".wnsepvq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/ctr":
                    try:
                        savefile = file(temp_file + ".feedctrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedctrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/asq":
                    try:
                        savefile = file(temp_file + ".feedasq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedasq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/bes_winq/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_winq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_winq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/bes_winq_adx/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_winq_adx", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_winq_adx", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/bes_remarketq/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_remarketq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_remarketq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/mixcmd/wise/mixq":
                    try:
                        savefile = file(temp_file + ".feedmixasqroiqformmodel", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedmixasqroiqformmodel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/asq/ad_model":
                    try:
                        savefile = file(temp_file + ".feedasqadmodel", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedasqadmodel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/asq/ad_model_new":
                    try:
                        savefile = file(temp_file + ".feedasqadmodel2", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedasqadmodel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/asq/ad_img_model":
                    try:
                        savefile = file(temp_file + ".feedasqad_imgmodel", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedasqad_imgmodel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/asq/ad_video_model":
                    try:
                        savefile = file(temp_file + ".feedasqad_videomodel", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedasqad_videomodel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/ctrq_eplayq":
                    try:
                        savefile = file(temp_file + ".ctrq_eplayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".ctrq_eplayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/only_ctrq":
                    try:
                        savefile = file(temp_file + ".only_ctrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".only_ctrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/smallvideoasq_eplayq":
                    try:
                        savefile = file(temp_file + ".smallvideoasq_eplayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".smallvideoasq_eplayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/smallvideoasq_area_eplayq":
                    try:
                        savefile = file(temp_file + ".smallvideoasq_area_eplayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".smallvideoasq_area_eplayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/feed_areaq_ov":
                    try:
                        savefile = file(temp_file + ".feed_areaq_ov", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feed_areaq_ov", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/feed_areaq":
                    try:
                        savefile = file(temp_file + ".feed_areaq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feed_areaq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/only_smallvideoasq_area":
                    try:
                        savefile = file(temp_file + ".only_smallvideoasq_area", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".only_smallvideoasq_area", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/only_smallvideoasq":
                    try:
                        savefile = file(temp_file + ".only_smallvideoasq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".only_smallvideoasq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feed/wise/videofeedasq":
                    try:
                        savefile = file(temp_file + ".videofeedasq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".videofeedasq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                elif item[0] == "/feedroiq/wise/predict_sort":
                    try:
                        savefile = file(temp_file + ".feedroiq_sort", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_sort", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/unified_feedroiq_activate/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_activate", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_activate", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_credit/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_credit", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_credit", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_grade/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_grade", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_grade", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_novel/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_novel", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_novel", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/feedpayroiq_wx_game/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedpayroiq_wx_game", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpayroiq_wx_game", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_livevideo/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_livevideo", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_livevideo", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_livevideo_prod/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_livevideo_prod", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_livevideo_prod", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_livevideo_deep/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_livevideo_deep", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_livevideo_deep", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_turnup/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_turnup", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_turnup", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_store_link/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_store_link", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_store_link", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_dxd/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_dxd", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_dxd", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/unified_feedroiq_form/wise/predict":
                    try:
                        savefile = file(temp_file + ".unified_feedroiq_form", "w")
                    except:
                        raise asmoduleerror(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".unified_feedroiq_form", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcnewarchctrdata = []
                    self.ztcnewarchctrdata = temp_result
                    return true
                elif item[0] == "/feedroiq/wise/feedroiq_dnn_form":
                    try:
                        savefile = file(temp_file + ".feedroiq_dnn_form", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_dnn_form", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq/wise/feedroiq_dnn_activate":
                    try:
                        savefile = file(temp_file + ".feedroiq_dnn_activate", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_dnn_activate", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq/wise/feedroiq_mod_unitid_exp":
                    try:
                        savefile = file(temp_file + ".feedroiq_mod_unitid_exp", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_mod_unitid_exp", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/feed_e2eq":
                    try:
                        savefile = file(temp_file + ".feed_e2eq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feed_e2eq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq/wise/feedroiq_dnn_ecommerce":
                    try:
                        savefile = file(temp_file + ".feedroiq_dnn_ecommerce", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_dnn_ecommerce", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq/wise/feedroiq_dnn_paytype":
                    try:
                        savefile = file(temp_file + ".feedroiq_dnn_paytype", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_dnn_paytype", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True

                elif item[0] == "/feedroiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedbesroiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedbesroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedbesroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedwconvq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedwconvq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedwconvq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedstoreroiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedstoreroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedstoreroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedbesroiq_abacus/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedbesroihq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedbesroihq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/videoroiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".videoroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".videoroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/dnnimageq":
                    try:
                        savefile = file(temp_file + ".imageuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".imageuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/dnnimageqv":
                    try:
                        savefile = file(temp_file + ".imageuserqv", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".imageuserqv", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/dnnimageq_credit":
                    try:
                        savefile = file(temp_file + ".credit_imageuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".credit_imageuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/unifysortq/feed/predict":
                    try:
                        savefile = file(temp_file + ".feedunifysortq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedunifysortq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/dnnimageq_small":
                    try:
                        savefile = file(temp_file + ".imageuserq_small", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".imageuserq_small", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/feeddeeproiq":
                    try:
                        savefile = file(temp_file + ".feeddeeproiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeddeeproiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/mtq_eplay":
                    try:
                        savefile = file(temp_file + ".mtq_eplay", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".mtq_eplay", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/user":
                    try:
                        savefile = file(temp_file + ".feeduserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeduserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/userx":
                    try:
                        savefile = file(temp_file + ".feeduserqx", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeduserqx", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/deeproiuserq":
                    try:
                        savefile = file(temp_file + ".deeroiuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".deeproiuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/dislikeuserq":
                    try:
                        savefile = file(temp_file + ".dislikeuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".dislikeuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/infor_titleq":
                    try:
                        savefile = file(temp_file + ".infor_titleq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".infor_titleq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/feedqueryq":
                    try:
                        savefile = file(temp_file + ".feedqueryq", "w")
                    except:
                        raise AsModuleError(filename + "feedqueryq")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedqueryq", "w")
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/userhc":
                    try:
                        savefile = file(temp_file + ".feeduserqhc", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeduserqhc", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/userrv":
                    try:
                        savefile = file(temp_file + ".feeduserqrewardvideo", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeduserqrewardvideo", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/rewardvideo/ctrq":
                    try:
                        savefile = file(temp_file + ".rewardvideoctrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".rewardvideoctrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/rewardvideo/cvrq":
                    try:
                        savefile = file(temp_file + ".rewardvideocvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".rewardvideocvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/rewardvideo/roiq":
                    try:
                        savefile = file(temp_file + ".rewardvideoroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".rewardvideoroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/ann":
                    try:
                        savefile = file(temp_file + ".feedannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/ocpcuserq":
                    try:
                        savefile = file(temp_file + ".ocpcuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".ocpcuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/roiuserq":
                    try:
                        savefile = file(temp_file + ".feedroiuserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiuserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/verroinnq":
                    try:
                        savefile = file(temp_file + ".verroinnq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".verroinnq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/besannq":
                    try:
                        savefile = file(temp_file + ".besannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".besannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/videofeedannq":
                    try:
                        savefile = file(temp_file + ".videofeedannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".videofeedannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/besnovelannq":
                    try:
                        savefile = file(temp_file + ".besnovelannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".besnovelannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/vernovelannq":
                    try:
                        savefile = file(temp_file + ".vernovelannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".vernovelannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/tiebaannq":
                    try:
                        savefile = file(temp_file + ".tiebaannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".tiebaannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/tbctcvruserq":
                    try:
                        savefile = file(temp_file + ".tbctcvruserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".tbctcvruserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/verctcvruserq":
                    try:
                        savefile = file(temp_file + ".verctcvruserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".verctcvruserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/abacus_verctcvruserq":
                    try:
                        savefile = file(temp_file + ".abacus_verctcvruserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".abacus_verctcvruserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/besintentq":
                    try:
                        savefile = file(temp_file + ".besintentq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".besintentq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/besscvrannq":
                    try:
                        savefile = file(temp_file + ".besscvrannq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".besscvrannq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/besctcvruserq":
                    try:
                        savefile = file(temp_file + ".besctcvruserq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".besctcvruserq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/sim":
                    try:
                        savefile = file(temp_file + ".feedsimq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedsimq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/rel":
                    try:
                        savefile = file(temp_file + ".feedrelq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedrelq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/intentxq":
                    try:
                        savefile = file(temp_file + ".intentxq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".intentxq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/gxyvideofeedctrq/wise/predict":
                    try:
                        savefile = file(temp_file + ".videofeedctrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".videofeedctrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedcloseq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedcloseq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedcloseq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/tieba/cvrq/wise":
                    try:
                        savefile = file(temp_file + ".tiebacvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".tiebacvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/vc/asq/novelcvrq":
                    try:
                        savefile = file(temp_file + ".vc_novelcvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".vc_novelcvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/vc/asq/rewardcvrq":
                    try:
                        savefile = file(temp_file + ".vc_rewardcvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".vc_rewardcvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/vc/asq/tbcvrq":
                    try:
                        savefile = file(temp_file + ".vc_tbcvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".vc_tbcvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/slideq":
                    try:
                        savefile = file(temp_file + ".slideq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".slideq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/interestq":
                    try:
                        savefile = file(temp_file + ".feedinterestq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedinterestq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/bes":
                    try:
                        savefile = file(temp_file + ".feedbesq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedbesq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/wise/bes_lq":
                    try:
                        savefile = file(temp_file + ".feedbesq_lq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedbesq_lq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/bes/asq_gpu":
                    try:
                        savefile = file(temp_file + ".feeddnnbesqgpu", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeddnnbesqgpu", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/bes/asq":
                    try:
                        savefile = file(temp_file + ".feeddnnbesq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeddnnbesq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/imageq":
                    try:
                        savefile = file(temp_file + ".feedimageq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedimageq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feed/as/eplayq":
                    try:
                        savefile = file(temp_file + ".feedeplayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedeplayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.feedeplayqData = []
                    self.feedeplayqData = temp_result
                    return True
                elif item[0] == "/feed/as/eplayq_abacus_auto":
                    try:
                        savefile = file(temp_file + ".feedeplayq_auto", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedeplayq_auto", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.feedeplayqData = []
                    self.feedeplayqData = temp_result
                    return True
                elif item[0] == "/feed/as/eplayq_abacus_nonauto":
                    try:
                        savefile = file(temp_file + ".feedeplayq_nonauto", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedeplayq_nonauto", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.feedeplayqData = []
                    self.feedeplayqData = temp_result
                    return True
                elif item[0] == "/feed/as/eplay_convq":
                    try:
                        savefile = file(temp_file + ".eplay_convq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".eplay_convq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.eplayconvqData = []
                    self.eplayconvqData = temp_result
                    return True
                elif item[0] == "/feed/as/ceplayq_eplay_convq":
                    try:
                        savefile = file(temp_file + ".ceplayq_eplay_convq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".ceplayq_eplay_convq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedscvrq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedscvrq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedscvrq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.feedscvrqData = []
                    self.feedscvrqData = temp_result
                    return True
                elif item[0] == "/feed/as/proq":
                    try:
                        savefile = file(temp_file + ".proq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".proq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedroiq_ocpm/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedroiq_ocpm", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedroiq_ocpm", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/preconvq/wise/predict":
                    try:
                        savefile = file(temp_file + ".preconvq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".preconvq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/reachq/wise/predict":
                    try:
                        savefile = file(temp_file + ".reachq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".reachq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedpayq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedpayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/bes_rawdeeproiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_rawdeeproiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_rawdeeproiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/bes_assistq/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_assistq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_assistq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/bes_assistq1/wise/predict":
                    try:
                        savefile = file(temp_file + ".bes_assistq1", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".bes_assistq1", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedecommpayq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedecommpayq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedecommpayq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/new_besassistq/wise/predict":
                    try:
                        savefile = file(temp_file + ".new_besassistq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".new_besassistq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedcpc_pv_assistq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedcpc_pv_assistq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedcpc_pv_assistq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/k12flq/wise/predict":
                    try:
                        savefile = file(temp_file + ".k12flq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".k12flq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedpayroiq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedpayroiq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpayroiq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/ltvq/wise/predict":
                    try:
                        savefile = file(temp_file + ".ltvq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".ltvq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/ltvq_multi_class/wise/predict":
                    try:
                        savefile = file(temp_file + ".ltvq_multi_class", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".ltvq_multi_class", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedpositionq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feedpositionq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpositionq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedpositionq/wise/positionq_ue_lr":
                    try:
                        savefile = file(temp_file + ".feedpositionq_ue", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpositionq_ue", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feedpositionq/wise/positionq_eshow":
                    try:
                        savefile = file(temp_file + ".feedpositionq_eshow", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feedpositionq_eshow", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                elif item[0] == "/feeddislikeasnnq/wise/predict":
                    try:
                        savefile = file(temp_file + ".feeddislikeasnnq", "w")
                    except:
                        raise AsModuleError(filename + "中间文件未生成")
                    savefile.write(item[1])
                    savefile.flush()
                    savefile.close()
                    fp = open(temp_file + ".feeddislikeasnnq", 'r')
                    temp_result = json.load(fp, 'gb2312')
                    self.ztcNewarchCtrData = []
                    self.ztcNewarchCtrData = temp_result
                    return True
                else:
                    return False
        else:
            return False

    def saveToFile(self, path):
        """
        将proxy桩数据保存至文件
        """
        self.path = path
        lastTime  = os.path.getmtime(self.path)
        with open(path + '.bak', "w") as f:
            f.write(self.toString())

        os.utime(self.path + ".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True


class NewPredictorStub(ServerComponent):
    """
    new predictor stub comp
    """
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        ServerComponent.__init__(self)
        self.user = Global.user
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/new_predictor_stub"
        self.conf_proxystub_new = UlConf(self,'new_predictor.conf',path=self.path+"/conf/new_predictor.conf",env_num=self.env_num)

        self.proxy_input = self.path + "/data/content_file.txt"


        self.temp_file = self.path + "/data/middle.info"
        self.proxy_stub_data_base = NewPredictorStubData()
        self.proxy_stub_data = NewPredictorStubData()
        self.proxy_stub_data.saveToFile(self.proxy_input)
        #self.arguments = "-c ./conf/proxy_stub.conf >>screen_output 2>&1"
        self.arguments = "-u >>screen_output 2>&1"
        self.ntlog="proxy.log"
        self.wflog="proxy_stub.log.wf"
        self.threads_num = 6

    def setWnsepvqData(self, dictlist):
        """set data for wnsepvq"""
        return self.proxy_stub_data.\
                upPredictorWnsepvqData(dictlist, self.proxy_input, self.temp_file)

    def setIntentqData(self, dictlist):
        """set data for intent q"""
        return self.proxy_stub_data.\
                upPredictorIntentqData(dictlist, self.proxy_input, self.temp_file)

    def setIntentxqData(self, dictlist):
        """set data for intenttrade q"""
        return self.proxy_stub_data.\
                upPredictorIntentxqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedxqData(self, dictlist):
        """set data for feedxq"""
        return self.proxy_stub_data.\
                upPredictorFeedxqData(dictlist, self.proxy_input, self.temp_file)

    def setEpvqData(self, dictlist):
        """set data for epv q"""
        return self.proxy_stub_data.\
                upPredictorEpvqData(dictlist, self.proxy_input, self.temp_file)

    def setAsqUserModelData(self, dictlist):
        """set data for feedasq user model"""
        return self.proxy_stub_data.upPredictorAsqUserModelData(dictlist, self.proxy_input, self.temp_file)

    def setFeedctrqData(self, dictlist):
        """set data for feed ctr q"""
        return self.proxy_stub_data.\
                upPredictorFeedCtrqData(dictlist, self.proxy_input, self.temp_file)

    def setFeednnqData(self, dictlist):
        """set data for feed nnq"""
        return self.proxy_stub_data.\
                upPredictorFeedNnqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqeqData(self, dictlist):
        """set data for feed asq eq"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqEqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqData(self, dictlist):
        """set data for feed asq"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqAdModelData(self, dictlist):
        """set data for feed asq"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqAdModelData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqAdModel2Data(self, dictlist):
        """set data for feed asq"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqAdModel2Data(dictlist, self.proxy_input, self.temp_file)

    def setFeedmixAsqAndRoiqFormModelData(self, dictlist):
        """set data for feed asq and roiq form"""
        return self.proxy_stub_data.\
                upPredictorFeedmixAsqAndRoiqFormModelData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqAdImgModelData(self, dictlist):
        """set data for feed asq ad_img_model"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqAdImgModelData(dictlist, self.proxy_input, self.temp_file)

    def setFeedasqAdVideoModelData(self, dictlist):
        """set data for feed asq ad_video_model"""
        return self.proxy_stub_data.\
                upPredictorFeedAsqAdVideoModelData(dictlist, self.proxy_input, self.temp_file)

    def setVideofeedasqFeedeplayqData(self, dictlist):
        """set data for videofeedasq feedeplayq"""
        return self.proxy_stub_data.\
                upPredictorVideofeedasqFeedeplayqData(dictlist, self.proxy_input, self.temp_file)

    def setOnlyVideofeedasqData(self, dictlist):
        """set data for only videofeedasq"""
        return self.proxy_stub_data.\
                upPredictorOnlyVideofeedasqData(dictlist, self.proxy_input, self.temp_file)

    def setSmallvideoasqEplayqData(self, dictlist):
        """set data for smallvideoasq eplayq"""
        return self.proxy_stub_data.\
                upPredictorSmallvideoasqEplayqData(dictlist, self.proxy_input, self.temp_file)

    def setSmallvideoasqAreaEplayqData(self, dictlist):
        """set data for smallvideoasqarea eplayq"""
        return self.proxy_stub_data.\
                upPredictorSmallvideoasqAreaEplayqData(dictlist, self.proxy_input, self.temp_file)

    def setOnlySmallvideoasqAreaData(self, dictlist):
        """set data for only smallvideoasqarea"""
        return self.proxy_stub_data.\
                upPredictorOnlySmallvideoasqAreaData(dictlist, self.proxy_input, self.temp_file)
    def setOnlySmallvideoasqData(self, dictlist):
        """set data for only smallvideoasq"""
        return self.proxy_stub_data.\
                upPredictorOnlySmallvideoasqData(dictlist, self.proxy_input, self.temp_file)

    def setVideofeedasqData(self, dictlist):
        """set data for videofeedasq"""
        return self.proxy_stub_data.\
                upPredictorVideofeedasqData(dictlist, self.proxy_input, self.temp_file)

    def setFeeduserqData(self, dictlist):
        """set data for feeduserq"""
        return self.proxy_stub_data.\
                upPredictorFeedUserqData(dictlist, self.proxy_input, self.temp_file)

    def setFeeduserqxData(self, dictlist):
        """set data for feeduserqx"""
        return self.proxy_stub_data.\
                upPredictorFeedUserqxData(dictlist, self.proxy_input, self.temp_file)

    def setFeeduserqhcData(self, dictlist):
        """set data for feeduserqhc"""
        return self.proxy_stub_data.\
                upPredictorFeedUserqhcData(dictlist, self.proxy_input, self.temp_file)

    def setFeeduserqrewardvideoData(self, dictlist):
        """set data for feeduserqrewardvideo"""
        return self.proxy_stub_data.\
                upPredictorFeedUserqrewardvideoData(dictlist, self.proxy_input, self.temp_file)

    def setRewardvideoctrqData(self, dictlist):
        """set data for rewardvideoctrq"""
        return self.proxy_stub_data.\
                upPredictorRewardvideoctrqData(dictlist, self.proxy_input, self.temp_file)
    
    def setRewardvideocvrqData(self, dictlist):
        """set data for rewardvideocvrq"""
        return self.proxy_stub_data.\
                upPredictorRewardvideocvrqData(dictlist, self.proxy_input, self.temp_file)

    def setRewardvideoroiqData(self, dictlist):
        """set data for rewardvideoroiq"""
        return self.proxy_stub_data.\
                upPredictorRewardvideoroiqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedannqData(self, dictlist):
        """set data for feedannq"""
        return self.proxy_stub_data.upPredictorFeedAnnqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setImageuserqData(self, dictlist):
        """set data for imageuserq"""
        return self.proxy_stub_data.upPredictorImageUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setImageuserqvData(self, dictlist):
        """set data for imageuserqv"""
        return self.proxy_stub_data.upPredictorImageUserqvData( \
                dictlist, self.proxy_input, self.temp_file)

    def setCreditImageuserqData(self, dictlist):
        """set data for credit imageuserq"""
        return self.proxy_stub_data.upPredictorCreditImageUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setImageuserq_smallData(self, dictlist):
        """set data for imageuserqv"""
        return self.proxy_stub_data.upPredictorImageUserq_smallData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedDeeproiqData(self, dictlist):
        """set data for feeddeeproiuserq"""
        return self.proxy_stub_data.upPredictorFeedDeeproiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setMtqEplayData(self, dictlist):
        """set data for mtq_eplay"""
        return self.proxy_stub_data.upPredictorMtqEplayData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedUnifySortqData(self, dictlist):
        """set data for feedunifysortq"""
        return self.proxy_stub_data.upPredictorFeedUnifySortqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setDeeproiuserqData(self, dictlist):
        """set data for deeproiuserq"""
        return self.proxy_stub_data.upPredictorDeeproiUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setDislikeuserqData(self, dictlist):
        """set data for dislikeuserq"""
        return self.proxy_stub_data.upPredictorDislikeUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setInfor_titleqData(self, dictlist):
        """set data for Infor_titleq"""
        return self.proxy_stub_data.upPredictorInfor_titleqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setDssmQueryData(self, dictlist):
        """set data for dislikeuserq"""
        return self.proxy_stub_data.upPredictorDssmQueryData( \
                dictlist, self.proxy_input, self.temp_file)

    def setExamqData(self, dictlist):
        """set data for examq"""
        return self.proxy_stub_data.upExamqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setOcpcuserqData(self, dictlist):
        """set data for ocpcuserq"""
        return self.proxy_stub_data.upPredictorOcpcUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setRoiuserqData(self, dictlist):
        """set data for feedroiuserq"""
        return self.proxy_stub_data.upPredictorRoiUserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setVerroinnqData(self, dictlist):
        """set data for verroinnq"""
        return self.proxy_stub_data.upPredictorVerroinnqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesannqData(self, dictlist):
        """set data for besannq"""
        return self.proxy_stub_data.upPredictorBesannqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setVideofeedannqData(self, dictlist):
        """set data for videofeedannq"""
        return self.proxy_stub_data.upPredictorVideofeedannqData( \
                dictlist, self.proxy_input, self.temp_file)
    
    def setBesnovelannqData(self, dictlist):
        """set data for besnovelannq"""
        return self.proxy_stub_data.upPredictorBesnovelannqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setVernovelannqData(self, dictlist):
        """set data for vernovelannq"""
        return self.proxy_stub_data.upPredictorVernovelannqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setTiebaannqData(self, dictlist):
        """set data for tiebaannq"""
        return self.proxy_stub_data.upPredictorTiebaannqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setTbctcvruserqData(self, dictlist):
        """set data for tbctcvruserq"""
        return self.proxy_stub_data.upPredictorTbctcvruserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setVerctcvruserqData(self, dictlist):
        """set data for verctcvruserq"""
        return self.proxy_stub_data.upPredictorVerctcvruserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setAbacusverctcvruserqData(self, dictlist):
        """set data for abacus_verctcvruserq"""
        return self.proxy_stub_data.upPredictorAbacusverctcvruserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesscvrannqData(self, dictlist):
        """set data for besscvrannq"""
        return self.proxy_stub_data.upPredictorBesscvrannqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesctcvruserqData(self, dictlist):
        """set data for besctcvruserq"""
        return self.proxy_stub_data.upPredictorBesctcvruserqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedStoreRoiqData(self, dictlist):
        """set data for feedstoreroiq"""
        return self.proxy_stub_data.upPredictorFeedStoreRoiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setVideoRoiqData(self, dictlist):
        """set data for videoroiq"""
        return self.proxy_stub_data.upPredictorVideoRoiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqData(self, dictlist):
        """set data for feedbesroihq"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqData0(self, dictlist):
        """set data for feedbesroihq"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqData0( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqData1(self, dictlist):
        """set data for feedbesroihq"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqData1( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqData2(self, dictlist):
        """set data for feedbesroihq"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqData2( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqData3(self, dictlist):
        """set data for feedbesroihq"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqData3( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiHqColdboostData(self, dictlist):
        """set data for feedbesroihq_coldboost"""
        return self.proxy_stub_data.upPredictorFeedBesRoiHqColdboostData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedRoiqDeepData(self, dictlist):
        """set data for feedroiq_deep"""
        return self.proxy_stub_data.upPredictorFeedRoiqDeepData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedRoiqGameData(self, dictlist):
        """set data for feedroiq_game"""
        return self.proxy_stub_data.upPredictorFeedRoiqGameData( \
                dictlist, self.proxy_input, self.temp_file)

    def setfeeddislikeasnnqData(self, dictlist):
        """set data for feedroiq_deep_general"""
        return self.proxy_stub_data.upPredictorfeeddislikeasnnqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedRoiqDeepGeneralData(self, dictlist):
        """set data for feedroiq_deep_general"""
        return self.proxy_stub_data.upPredictorFeedRoiqDeepGeneralData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesDeeproiqData(self, dictlist):
        """set data for bes_deeproiq"""
        return self.proxy_stub_data.upPredictorBesDeeproiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesPayDeeproiqData(self, dictlist):
        """set data for bes_paydeeproiq"""
        return self.proxy_stub_data.upPredictorBesPayDeeproiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesRawDeeproiqData(self, dictlist):
        """set data for bes_rawdeeproiq"""
        return self.proxy_stub_data.upPredictorBesRawDeeproiqData( \
                dictlist, self.proxy_input, self.temp_file)
    
    def setBesRemainDeeproiqData(self, dictlist):
        """set data for bes_remaindeeproiq"""
        return self.proxy_stub_data.upPredictorBesRemainDeeproiqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesWinqData(self, dictlist):
        """set data for bes_winq"""
        return self.proxy_stub_data.upPredictorBesWinqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesWinqAdxData(self, dictlist):
        """set data for bes_winq_adx"""
        return self.proxy_stub_data.upPredictorBesWinqAdxData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesRemarketqData(self, dictlist):
        """set data for bes_remarketq"""
        return self.proxy_stub_data.upPredictorBesRemarketqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedsimqData(self, dictlist):
        """set data for feedsimq"""
        return self.proxy_stub_data.upPredictorFeedSimqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedrelqData(self, dictlist):
        """set data for feedrelq"""
        return self.proxy_stub_data.upPredictorFeedRelqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeednnnsqData(self, dictlist):
        """set data for feednnnsq"""
        return self.proxy_stub_data.\
                upPredictorFeednnnsqData(dictlist, self.proxy_input, self.temp_file)

    def setWtiebaqData(self, dictlist):
        """set data for wtieba q"""
        return self.proxy_stub_data.\
                upPredictorWtiebaqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedtbqData(self, dictlist):
        """set data for feedtbq"""
        return self.proxy_stub_data.upPredictorFeedtbqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setGxyfeedtbappqData(self, dictlist):
         """set data for gxyfeedtbappq"""
         return self.proxy_stub_data.upPredictorGxyfeedtbappqData( \
                 dictlist, self.proxy_input, self.temp_file)

    def setFeedhcqData(self, dictlist):
        """set data for feedhcq"""
        return self.proxy_stub_data.upPredictorFeedhcqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setRoiqData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorRoiqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqSortData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqSortData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqActivateData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqActivateData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqActivate2Data(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqActivate2Data(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqFormData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqFormData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqForm2Data(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqForm2Data(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqCreditData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqCreditData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqLivevideoData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqLivevideoData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqLivevideoDeepData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqLivevideoDeepData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqLivevideoProdData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqLivevideoProdData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqTurnupData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqTurnupData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqStoreLinkData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqStoreLinkData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqDxdData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqDxdData(dictlist, self.proxy_input, self.temp_file)
 
    def setUnifiedFeedroiqAssistData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqAssistData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqGradeData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqGradeData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqLtvData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqLtvData(dictlist, self.proxy_input, self.temp_file)
    
    def setEshowconvqData(self, dictlist):
        """set data for eshow_convq"""
        return self.proxy_stub_data.\
                upPredictorEshowconvqData(dictlist, self.proxy_input, self.temp_file)


    def setUnifiedFeedroiqInsuranceData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqInsuranceData(dictlist, self.proxy_input, self.temp_file)

    def setUnifiedFeedroiqNovelData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorUnifiedFeedroiqNovelData(dictlist, self.proxy_input, self.temp_file)

    def setFeedpayroiqWxGameData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedpayroiqWxGameData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqDnnFormData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqdnnformData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqDnnActivateData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqdnnactivateData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqModUnitidExpData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqModUnitidExpData(dictlist, self.proxy_input, self.temp_file)

    def setFeedE2eqData(self, dictlist):
        """set data for e2e q"""
        return self.proxy_stub_data.\
                upPredictorFeedE2eqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqDnnEcommerceData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqdnnecommerceData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqDnnPaytypeData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqdnnpaytypeData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqGeneralData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqGeneralData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqFormData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqFormData(dictlist, self.proxy_input, self.temp_file)

    def setFeedroiqActivateData(self, dictlist):
        """set data for roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedroiqActivateData(dictlist, self.proxy_input, self.temp_file)

    def setFeedBesRoiqData(self, dictlist):
        """set data for feed bes roi q"""
        return self.proxy_stub_data.\
                upPredictorFeedBesRoiqData(dictlist, self.proxy_input, self.temp_file)

    def setClkqData(self, dictlist):
        """set data for clk q"""
        return self.proxy_stub_data.\
                upPredictorClkqData(dictlist, self.proxy_input, self.temp_file)

    def setDislikeqData(self, dictlist):
        """set data for dislike q"""
        return self.proxy_stub_data.\
                upPredictorDislikeqData(dictlist, self.proxy_input, self.temp_file)

    def setPositionqData(self, dictlist):
        """set data for positionq"""
        return self.proxy_stub_data.\
                upPredictorPositionqData(dictlist, self.proxy_input, self.temp_file)

    def setPositionqUeData(self, dictlist):
        """set data for positionq_ue"""
        return self.proxy_stub_data.\
                upPredictorPositionqUeData(dictlist, self.proxy_input, self.temp_file)

    def setPositionqEshowData(self, dictlist):
        """set data for positionq_eshow"""
        return self.proxy_stub_data.\
                upPredictorPositionqEshowData(dictlist, self.proxy_input, self.temp_file)

    def setUsqData(self, dictlist):
        """set data for usq"""
        return self.proxy_stub_data.\
                upPredictorUsqData(dictlist, self.proxy_input, self.temp_file)

    def setLabelmodelConvertData(self, dictlist):
        """set data for labelmodel_convertq"""
        return self.proxy_stub_data.\
                upPredictorLabelmodelConvertData(dictlist, self.proxy_input, self.temp_file)

    def setLabelmodelDelayData(self, dictlist):
        """set data for labelmodel_delayq"""
        return self.proxy_stub_data.\
                upPredictorLabelmodelDelayData(dictlist, self.proxy_input, self.temp_file)



    def setWconvqData(self, dictlist):
        """set data for wconv q"""
        return self.proxy_stub_data.\
                upPredictorWconvqData(dictlist, self.proxy_input, self.temp_file)

    def setVideofeedctrqData(self, dictlist):
        """set data for Videofeedctr q"""
        return self.proxy_stub_data.\
                upPredictorVideofeedctrqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedcloseqData(self, dictlist):
        """set data for feedclose q"""
        return self.proxy_stub_data.\
                upPredictorFeedcloseqData(dictlist, self.proxy_input, self.temp_file)

    def setSlideqData(self, dictlist):
        """set data for slideq q"""
        return self.proxy_stub_data.\
                upPredictorSlideqData(dictlist, self.proxy_input, self.temp_file)

    def setVcnovelcvrqData(self, dictlist):
        "set data for vc_novelcvrq"
        return self.proxy_stub_data.\
                upPredictorVcnovelcvrqData(dictlist, self.proxy_input, self.temp_file)

    def setVcrewardcvrqData(self, dictlist):
        "set data for vc_rewardcvrq"
        return self.proxy_stub_data.\
                upPredictorVcrewardcvrqData(dictlist, self.proxy_input, self.temp_file)

    def setVctbcvrqData(self, dictlist):
        "set data for vc_tbcvrq"
        return self.proxy_stub_data.\
                upPredictorVctbcvrqData(dictlist, self.proxy_input, self.temp_file)

    def setFeedinterestqData(self, dictlist):
        """set data for feedinterestq"""
        return self.proxy_stub_data.upPredictorFeedinterestqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedbesqData(self, dictlist):
        """set data for feedbesq"""
        return self.proxy_stub_data.upPredictorFeedbesqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedbeslqData(self, dictlist):
        """set data for feedbeslq"""
        return self.proxy_stub_data.upPredictorFeedbeslqData( \
                dictlist, self.proxy_input, self.temp_file)
    
    def setFeeddnnbesqgpuData(self, dictlist):
        """set data for feeddnnbesqgpu"""
        return self.proxy_stub_data.upPredictorFeeddnnbesqgpuData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeeddnnbesqData(self, dictlist):
        """set data for feeddnnbesq"""
        return self.proxy_stub_data.upPredictorFeeddnnbesqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedimageqData(self, dictlist):
        """set data for feedimageq"""
        return self.proxy_stub_data.upPredictorFeedimageqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedeplayqData(self, dictlist):
        """set data for feedeplayq"""
        return self.proxy_stub_data.upPredictorFeedeplayqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setEplayconvqData(self, dictlist):
        """set data for eplay_convq"""
        return self.proxy_stub_data.upPredictorEplayconvqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setceplayqEplayconvqData(self, dictlist):
        """set data for ceplayq_eplay_convq"""
        return self.proxy_stub_data.upPredictorceplayqEplayconvqData( \
                dictlist, self.proxy_input, self.temp_file)
    def setverticalCeplayqEplayconvqData(self, dictlist):
        """set data for vertical_eplay_convq"""
        return self.proxy_stub_data.upPredictorverticalCeplayqEplayconvqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedeplayqAutoData(self, dictlist):
        """set data for feedeplayq autoplay"""
        return self.proxy_stub_data.upPredictorFeedeplayqAutoData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedeplayqNonautoData(self, dictlist):
        """set data for feedeplayq non-autoplay"""
        return self.proxy_stub_data.upPredictorFeedeplayqNonautoData( \
                dictlist, self.proxy_input, self.temp_file)

    def setFeedscvrqData(self, dictlist):
        """set data for feedscvrq"""
        return self.proxy_stub_data.upPredictorFeedscvrqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setProqData(self, dictlist):
        """set data for proq"""
        return self.proxy_stub_data.upPredictorProqData( \
                dictlist, self.proxy_input, self.temp_file)

    def setOcpmRoiqData(self, dictlist):
        """set data for roi q for ocpm only"""
        return self.proxy_stub_data.upPredictorOcpmRoiqData( \
               dictlist, self.proxy_input, self.temp_file)

    def setOcpmAsqData(self, dictlist):
        """set data for asq for ocpm only"""
        return self.proxy_stub_data.upPredictorOcpmAsqData( \
               dictlist, self.proxy_input, self.temp_file)

    def setPreconvqData(self, dictlist):
        """set data for preconvq"""
        return self.proxy_stub_data.upPredictorPreconvqData( \
               dictlist, self.proxy_input, self.temp_file)

    def setReachqData(self, dictlist):
        """set data for reachq"""
        return self.proxy_stub_data.upPredictorReachqData( \
               dictlist, self.proxy_input, self.temp_file)

    def setFeedpayqData(self, dictlist):
        """set data for feedpayq"""
        return self.proxy_stub_data.upPredictorFeedpayqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setBesAssistqData(self, dictlist):
        """set data for bes_assistq"""
        return self.proxy_stub_data.upPredictorBesAssistqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setBesAssistqResourceData(self, dictlist):
        """ set resource data for bes_assistq """
        return self.proxy_stub_data.upPredictorBesAssistqResourceInfoData( \
                dictlist, self.proxy_input, self.temp_file)

    def setNewBesAssistqResourceData(self, dictlist):
        """ set resource data for bes_assistq """
        return self.proxy_stub_data.upPredictorNewBesAssistqResourceInfoData( \
                dictlist, self.proxy_input, self.temp_file)

    def setBesAssistq1Data(self, dictlist):
        """set data for bes_assistq1"""
        return self.proxy_stub_data.upPredictorBesAssistq1Data( \
            dictlist, self.proxy_input, self.temp_file)

    def setNewBesAssistqData(self, dictlist):
        """set data for new_besassistq"""
        return self.proxy_stub_data.upPredictorNewBesAssistqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setFeedcpcPvAssistqData(self, dictlist):
        """set data for feeccpc_pv_assistq"""
        return self.proxy_stub_data.upPredictorFeedcpcPvAssistqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setFeedecommpayqData(self, dictlist):
        """set data for feedecommpayq"""
        return self.proxy_stub_data.upPredictorFeedecommpayqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setK12flqData(self, dictlist):
        """set data for k12flq"""
        return self.proxy_stub_data.upPredictorK12flqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setFeedpayroiqData(self, dictlist):
        """set data for feedpayroiq """
        return self.proxy_stub_data.upPredictorFeedpayroiqData( \
            dictlist, self.proxy_input, self.temp_file)

    def setLtvqData(self, dictlist):
        """ set data for ltvq """
        return self.proxy_stub_data.upPredictorLtvqData(
            dictlist, self.proxy_input, self.temp_file)

    def setLtvqMultiClassData(self, dictlist):
        """ set data for ltvq_multi_class """
        return self.proxy_stub_data.upPredictorLtvqMultiClassData(
            dictlist, self.proxy_input, self.temp_file)

    def setListenPort(self, port):
        """setListenPort"""
        self.ListenPort = port
        #self.conf_proxystub.setValue("LISTEN_PORT",str(self.ListenPort))
        self.conf_proxystub_new.setValue("port", str(self.ListenPort))

    def getListenPort(self):
        """getListenPort"""
        if self.ListenPort == 0:
            #self.ListenPort = self.conf_proxystub.getValue("LISTEN_PORT")
            self.ListenPort = self.conf_proxystub_new.getValue("port")
        return self.ListenPort

    #def setMonitorPort(self, port):
    #    """setListenPort"""
    #    self.MonitorPort = port
    #    self.conf_proxystub_new.setValue("ubmonitor_socket_port",str(self.ListenPort))

    #def getMonitorPort(self):
    #    """getListenPort"""
    #    if self.MonitorPort == 0:
    #         self.MonitorPort = self.conf_proxystub_new.getValue("ubmonitor_socket_port")
    #    return self.MonitorPort

    def getPort(self):
        """no need"""
        return self.port

    #框架在每个case执行前负责调用各个stub的recover方法
    def recover(self):
        """recover"""
        self.proxy_stub_data.saveToFile(self.proxy_input)

if __name__ == "__main__":
    p_stub = NewPredictorStub(0, Global.env_path, "new_predictor_stub")
    p_stub.setUser(Global.user)
    ztcq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0322, "pv":1, \
    "q_name":"ztcq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0328, "pv":1, "q_name":"ztcq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    zcvrq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0132, "pv":1, \
    "q_name":"zcvrq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0318, "pv":1, "q_name":"zcvrq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztcsearchq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0333, "pv":1, \
    "q_name":"ztcsearchq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0334, "pv":1, "q_name":"ztcsearchq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztccateq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0443, "pv":1, \
    "q_name":"ztccateq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0444, "pv":1, "q_name":"ztccateq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztcfeedq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0443, "pv":1, \
    "q_name":"ztcfeedq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0444, "pv":1, "q_name":"ztcfeedq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztcfeedcvrq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0443, "pv":1, \
    "q_name":"ztcfeedcvrq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0444, "pv":1, "q_name":"ztcfeedcvrq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztcfeednnq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0443, "pv":1, \
    "q_name":"ztcfeednn_q", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0444, "pv":1, "q_name":"ztcfeednn_q", "is_pv_conf":False, \
    "q_error_no":0}]}]
    ztcfeedasq_data = [{"instance_error_no":0, "instance_results":[{"q":0.0443, "pv":1, \
    "q_name":"ztcfeedasq", "is_pv_conf":False, "q_error_no":0}]}, {"instance_error_no":0, \
    "instance_results":[{"q":0.0444, "pv":1, "q_name":"ztcfeedasq", "is_pv_conf":False, \
    "q_error_no":0}]}]
    p_stub.setZtcNewarchCtrData(ztcq_data)
    p_stub.setZtcNewarchCvrData(zcvrq_data)
    p_stub.setZtcNewarchZtcsearchqData(ztcsearchq_data)
    p_stub.setZtcNewarchZtccateqData(ztccateq_data)
    p_stub.setZtcNewarchZtcfeedqData(ztcfeedq_data)
    p_stub.setZtcNewarchZtcfeedcvrqData(ztcfeedcvrq_data)
    p_stub.setZtcNewarchZtcfeednnqData(ztcfeednnq_data)
    #p_stub.setZtcNewarchZtcfeedasqData(ztcfeedasq_data)
