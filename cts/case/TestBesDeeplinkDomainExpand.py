#!/usr/bin/env python
# -*- coding: gbk -*-

"""
@author: 
@copyright: Baidu Inc
@date: 2022.10.31
"""

from lib.feedasmodule.feedas_import import *

class TestBesDeeplinkDomainExpand(FeedAsCase):
    """TestBesDeeplinkDomainExpand"""
    OWNER = "lilianhao"
    RESTART = False
    quick = ["ALL"]
    slow = []
    daily = []
    ignorelist = []
    
    def setUp(self):
        """set_up"""
        # switches
        confdict = {
            "DYNC_feedproxy_switch":"1", 
            "DYNC_add_new_download_url":"1",
            "DYNC_enable_as_fill_apk_name":"1",
            "DYNC_enable_uas":"1",
            "DYNC_expand_deeplink_url_len":"1"
        }
        self.t.feedas.setConfsValue("switches", **confdict)
        
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "gid_conf[1].gid", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", "src_id_conf[1].src_id", 1251)

        self.t.feedas.ModifyConfByCfmod("feed_src_info",
            "feed_src_conf[src_id=1251].as_truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("show_control_exp", \
            "show_src_exp_conf[src_id=1251].exper[exper_id=0].truncate_num", 7)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].alive", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin", 
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].plugin_params.is_set_src_id_priority", 1)
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "gid_conf[gid=1].stra_desc[name=data_prepare]"
            ".plugin_desc[plugin_name=set_status].plugin_params.src_id_priority_list", '1092')
        self.t.feedas.ModifyConfByCfmod("strategy_plugin",
            "src_id_conf[src_id=1251].stra_desc[name=truncate]"
            ".plugin_desc[plugin_name=default_show_control].alive", 1)

    def test_bes_deeplink_domain_expand(self):
        """test_bes_deeplink_domain_expand"""
        feedbsdata = FeedAsFeedProxyStubData()
        
        update = [{"user_id": 111, "plan_id": 111, "unit_id": 111, "winfo_id": 111, "idea_id": 111, \
                "pic_transform_flag": 1, 'ori_mt_id':3176, 'width':370, 'height':245, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", \
                "mt_id": 3176, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                    'desc':'xiangqinxiangaiyijiaren', \
                    'na_url':'i1i2i3i4i5i6i7i8i9i10i11i12i13i14i15i16i17i18i19i20i21i22i23i24i25i26i27i28i29i30"\
                    "i31i32i33i34i35i36i37i38i39i40i41i42i43i44i45i46i47i48i49i50i51i52i53i54i55i56i57i58i59i60"\
                    "i61i62i63i64i65i66i67i68i69i70i71i72i73i74i75i76i77i78i79i80i81i82i83i84i85i86i87i88i89i90"\
                    "i91i92i93i94i95i96i97i98i99i100i101i102i103i104i105i106i107i108i109i110i111i112i113i114i115"\
                    "i116i117i118i119i120i121i122i123i124i125i126i127i128i129i130i131i132i133i134i135i136i137i138"\
                    "i139i140i141i142i143i144i145i146i147i148i149i150i151i152i153i154i155i156i157i158i159i160i161"\
                    "i162i163i164i165i166i167i168i169i170i171i172i173i174i175i176i177i178i179i180i181i182i183i184"\
                    "i185i186i187i188i189i190i191i192i193i194i195i196i197i198i199i200', \
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://image4.jpg'},\
                    {'image':'http://image5.jpg'},\
                    {'image':'http://image6.jpg'}]}"},
                {"user_id": 211, "plan_id": 211, "unit_id": 211, "winfo_id": 211, "idea_id":211, \
                "pic_transform_flag": 1, \
                "bid": 300, "title":"zhenaiwanglian", "desc":"love 2 ads desc", 'ori_mt_id':3177, \
                "target_url":"https://www.loving.com", "show_url":"www.loving.com", 'width':370, 'height':245, \
                "mt_id": 3177, "mt_json": "{'title':'zhenaihunlianhunjie','brand':'zhenaiwang', \
                    'desc':'xiangqinxiangaiyijiaren', \
                    'na_url':'i1i2i3i4i5i6i7i8i9i10i11i12i13i14i15i16i17i18i19i20i21i22i23i24i25i26i27i28i29i30"\
                    "i31i32i33i34i35i36i37i38i39i40i41i42i43i44i45i46i47i48i49i50i51i52i53i54i55i56i57i58i59i60"\
                    "i61i62i63i64i65i66i67i68i69i70i71i72i73i74i75i76i77i78i79i80i81i82i83i84i85i86i87i88i89i90"\
                    "i91i92i93i94i95i96i97i98i99i100i101i102i103i104i105i106i107i108i109i110i111i112i113i114i115"\
                    "i116i117i118i119i120i121i122i123i124i125i126i127i128i129i130i131i132i133i134i135i136i137i138"\
                    "i139i140i141i142i143i144i145i146i147i148i149i150i151i152i153i154i155i156i157i158i159i160i161"\
                    "i162i163i164i165i166i167i168i169i170i171i172i173i174i175i176i177i178i179i180i181i182i183i184"\
                    "i185i186i187i188i189i190i191i192i193i194i195i196i197i198i199i200i201i202i203i204i205i206i207"\
                    "i208i209i210i211i212i213i214i215i216i217i218i219i220i221i222i223i224i225i226i227i228i229i230"\
                    "i231i232i233i234i235i236i237i238i239i240i241i242i243i244i245i246i247i248i249i250i251i252i253"\
                    "i254i255i256i257i258i259i260i261i262i263i264i265i266i267i268i269i270i271i272i273i274i275i276"\
                    "i277i278i279i280i281i282i283i284i285i286i287i288i289i290i291i292i293i294i295i296i297i298i299"\
                    "i300i301i302i303i304i305i306i307i308i309i310i311i312i313i314i315i316i317i318i319i320i321i322"\
                    "i323i324i325i326i327i328i329i330i331i332i333i334i335i336i337i338i339i340i341i342i343i344i345"\
                    "i346i347i348i349i350i351i352i353i354i355i356i357i358i359i360i361i362i363i364i365i366i367i368"\
                    "i369i370i371i372i373i374i375i376i377i378i379i380i381i382i383i384i385i386i387i388i389i390i391"\
                    "i392i393i394i395i396i397i398i399i400i401i402i403i404i405i406i407i408i409i410i411i412i413i414"\
                    "i415i416i417i418i419i420i421i422i423i424i425i426i427i428i429i430i431i432i433i434i435i436i437"\
                    "i438i439i440i441i442i443i444i445i446i447i448i449i450i451i452i453i454i455i456i457i458i459i460"\
                    "i461i462i463i464i465i466i467i468i469i470i471i472i473i474i475i476i477i478i479i480i481i482i483"\
                    "i484i485i486i487i488i489i490i491i492i493i494i495i496i497i498i499i500i501i502i503i504i505i506"\
                    "i507i508i509i510i511i512i513i514i515i516i517i518i519i520i521i522i523i524i525i526i527i528i529"\
                    "i530i531i532i533i534i535i536i537i538i539i540i541i542i543i544i545i546i547i548i549i550i551i552"\
                    "i553i554i555i556i557i558i559i560i561i562i563i564i565i566i567i568i569i570i571i572i573i574i575"\
                    "i576i577i578i579i580i581i582i583i584i585i586i587i588i589i590i591i592i593i594i595i596i597i598"\
                    "i599i600',\
                    'url':'http://m.zhenai.com/from.do?channelId\d903251\subChannelId\d258914', \
                    'pictures':[{'image':'http://image6.jpg'}]}"}]
        feedbsdata.setAd(len(update), update)
        self.t.feedproxystub.setFPData(feedbsdata)
        
        confdict = {
                "src_num":1,
                "src_id_0":1251,
                "req_num_0":3,
                "passport":987654321,
                "baidu_id":"9EE5CDEAA29D10B31F940C434A447B9D",
                "general_trans_data":"{\"data_type\":\"feedas\",\"trans_info_list\":["
                "{\"key\":\"fenrun_1251\", \"value_list\":["
                "{\"key\": \"app_sid\", \"value\": \"ffb03d14\"}]},"
                "{\"key\":\"min_cpm\", \"value\":\"50\"}]}",
                "req_print":"wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;\
                wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;\
                cuid:A377367517B4C7570DE8A5B1EB191DD2"
                }
        self.t.feedas.setConfsValue("imas_tester", **confdict)

        bes_deeplink_domain_to_apk_name_dict = BesDeeplinkDomainToApkNameDict()
        bes_deeplink_domain_to_apk_name_dict.append(**{"domain":"baiduboxapp://", "apk_name":"baiduboxapp_apk_name"})
        self.t.feedas.setReloadFile(BesDeeplinkDomainToApkNameDict, bes_deeplink_domain_to_apk_name_dict)

        self.t.feedas.ModifyConfByCfmod("style_plugin",
            "style_stage_desc[stage_name=adv_mt_json_process]."
            "style_strategy_desc[strategy_name=set_adv_status]."
            "style_plugin_desc[plugin_name=general_status_set]."
            "alive", 1)
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name", "1")
        self.t.feedas.ModifyConfByCfmod("switches", "DYNC_bes_deeplink_adv_fill_apk_name_v2", "1")

        self.t.feedas.restart()
        self.t.tester.sendReq()

        exp_str = "general_status_set na_url: adv[111], " + \
            "deeplink[i1i2i3i4i5i6i7i8i9i10i11i12i13i14i15i16i17i18i19i20i21i22i23i24i25i26i27i28i29i30" + \
            "i31i32i33i34i35i36i37i38i39i40i41i42i43i44i45i46i47i48i49i50i51i52i53i54i55i56i57i58i59i60" + \
            "i61i62i63i64i65i66i67i68i69i70i71i72i73i74i75i76i77i78i79i80i81i82i83i84i85i86i87i88i89i90" + \
            "i91i92i93i94i95i96i97i98i99i100i101i102i103i104i105i106i107i108i109i110i111i112i113i114i115" + \
            "i116i117i118i119i120i121i122i123i124i125i126i127i128i129i130i131i132i133i134i135i136i137i138" + \
            "i139i140i141i142i143i144i145i146i147i148i149i150i151i152i153i154i155i156i157i158i159i160i161" + \
            "i162i163i164i165i166i167i168i169i170i171i172i173i174i175i176i177i178i179i180i181i182i183i184" + \
            "i185i186i187i188i189i190i191i192i193i194i195i196i197i198i199i200], size[2048]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))

        exp_str = "general_status_set na_url: adv[211], " + \
            "deeplink[i1i2i3i4i5i6i7i8i9i10i11i12i13i14i15i16i17i18i19i20i21i22i23i24i25i26i27i28i29i30" + \
            "i31i32i33i34i35i36i37i38i39i40i41i42i43i44i45i46i47i48i49i50i51i52i53i54i55i56i57i58i59i60" + \
            "i61i62i63i64i65i66i67i68i69i70i71i72i73i74i75i76i77i78i79i80i81i82i83i84i85i86i87i88i89i90" + \
            "i91i92i93i94i95i96i97i98i99i100i101i102i103i104i105i106i107i108i109i110i111i112i113i114i115" + \
            "i116i117i118i119i120i121i122i123i124i125i126i127i128i129i130i131i132i133i134i135i136i137i138" + \
            "i139i140i141i142i143i144i145i146i147i148i149i150i151i152i153i154i155i156i157i158i159i160i161" + \
            "i162i163i164i165i166i167i168i169i170i171i172i173i174i175i176i177i178i179i180i181i182i183i184" + \
            "i185i186i187i188i189i190i191i192i193i194i195i196i197i198i199i200i201i202i203i204i205i206i207" + \
            "i208i209i210i211i212i213i214i215i216i217i218i219i220i221i222i223i224i225i226i227i228i229i230" + \
            "i231i232i233i234i235i236i237i238i239i240i241i242i243i244i245i246i247i248i249i250i251i252i253" + \
            "i254i255i256i257i258i259i260i261i262i263i264i265i266i267i268i269i270i271i272i273i274i275i276" + \
            "i277i278i279i280i281i282i283i284i285i286i287i288i289i290i291i292i293i294i295i296i297i298i299" + \
            "i300i301i302i303i304i305i306i307i308i309i310i311i312i313i314i315i316i317i318i319i320i321i322" + \
            "i323i324i325i326i327i328i329i330i331i332i333i334i335i336i337i338i339i340i341i342i343i344i345" + \
            "i346i347i348i349i350i351i352i353i354i355i356i357i358i359i360i361i362i363i364i365i366i367i368" + \
            "i369i370i371i372i373i374i375i376i377i378i379i380i381i382i383i384i385i386i387i388i389i390i391" + \
            "i392i393i394i395i396i397i398i399i400i401i402i403i404i405i406i407i408i409i410i411i412i413i414" + \
            "i415i416i417i418i419i420i421i422i423i424i425i426i427i428i429i430i431i432i433i434i435i436i437" + \
            "i438i439i440i441i442i443i444i445i446i447i448i449i450i451i452i453i454i455i456i457i458i459i460" + \
            "i461i462i463i464i465i466i467i468i469i470i471i472i473i474i475i476i477i478i479i480i481i482i483" + \
            "i484i485i486i487i488i489i490i491i492i493i494i495i496i497i498i499i500i501i502i503i504i505i506" + \
            "i507i508i509i510i511i512i513i514i515i516i517i518i519i520i521i522i523i524i525i526i527i528i529" + \
            "i530i531i532i533i534i535i536i537i538], size[2048]"
        AssertTrue(self.t.checker.checkWfLogfromStr(exp_str))
        
        
