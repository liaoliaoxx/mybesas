# -*- coding:utf-8 -*-
##########################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
##########################################################################
"""
gen feedbs stub lib

Authors: zhangqian(zhangqian24@baidu.com)
Date:    2017/09/29 19:58:09
"""
import ConfigParser
import json
import linecache
import logging
import os
import sys
import shutil
import traceback

if sys.getdefaultencoding() != 'utf-8': 
    reload(sys) 
    sys.setdefaultencoding('utf-8')

class FeedbsStub(object):
    """生成feedbs的桩"""
    def __init__(self, mtid_list, conf_file, stub_path):
        
        self.mtid_list = mtid_list
        self.conf_file = conf_file
        self.stub_path = stub_path
        self._init_config()
        
    def gen_feedbs_advlist_stub(self):
        """
        Desc:
            生成feedbs的桩
        """
        try:
            adv_list = self.gen_all_advs(self.mtid_list)

            stub_json = {}
            stub_json["reserved"] = 0
        
            additional_list = self.mt_config.options('additional_info')
            for add_info in additional_list:
                add_value = self.mt_config.get('additional_info', add_info)
                add_value_json = json.loads(add_value)
                stub_json[add_info] = add_value_json
        
            stub_json["advs"] = adv_list 
            """
            old_str = linecache.getline(self.stub_path, 1)
        
            old_str = old_str.replace('\n', '')
            old_json = json.loads(old_str,encoding="utf-8")

            old_json["advs"] = adv_list
        
            new_str = json.dumps(old_json,ensure_ascii=False)
            #print new_str
            """
            stub_str = json.dumps(stub_json, ensure_ascii=False)
        
            fsf = file(self.stub_path, 'w')
            fsf.truncate()
            fsf.write(stub_str)
            fsf.close()
            
            return True
        except Exception as e:
            logging.warning(traceback.format_exc())
            logging.warning(e)
            print(e)
            print "Gen feedbs stub fail, please check!"
            return False
    
    def _init_config(self):
        """
        Desc:
            初始化读取mt配置文件，用于后续广告结构生成
        """
        try:
            cf = ConfigParser.ConfigParser()
            cf.read(self.conf_file)
            
            if not cf.has_section('json_list') \
            or not cf.has_section('di_list') \
            or not cf.has_section('adv_config') \
            or not cf.has_section('no_idkey'):
                logging.error("mt_info config format error, please check!!!")
                print("mt_info config format error, please check!!!")

                return False
            
            self.mt_config = cf

        except ConfigParser.Error as e:
            logging.error(e)
            print(e)

            return False

    def _get_mt_config(self, mt_id):
        """
        Desc:
            获取单个mt的配置
        Argus:
            mt_id
        Return:
            config_dict/None:表示当前mt结构的参数
        """
        try:
            if not self.mt_config.has_section(mt_id):
                logging.warning("mt[%s] has no config, please check mt_info.conf", mt_id)
                return None

            real_mt_id = self.mt_config.get(mt_id, 'mt_id')
            picture_num = self.mt_config.get(mt_id, 'picture_num')
            di_info = self.mt_config.get(mt_id, 'di_info')
            json_info = self.mt_config.get(mt_id, 'json_info')
            
            di_info_list = di_info.split(',')
            json_info_list = json_info.split(',')
            
            if not real_mt_id or len(di_info_list) <= 0 or len(json_info_list) <= 0:
                logging.warning("mt[%s] config error, please check mt_info.conf", mt_id)
                return None
        
            config_dict = {}
            config_dict["real_mt_id"] = real_mt_id
            config_dict["picture_num"] = picture_num
            config_dict["di_info_list"] = di_info_list
            config_dict["json_info_list"] = json_info_list

            return config_dict
        
        except Exception as e:
            logging.warning(e)
            
            return None

    def _get_di_info_material(self, di_material_name):
        """
        Desc：
            获取单个di_info结构内的物料
        """
        try:
            di_info_material = self.mt_config.get('di_list', di_material_name)
            return di_info_material

        except Exception as e:
            logging.warning(e)

            return None
    
    def _get_json_info_material(self, json_material_name):
        """
        Desc:
            获取单个json结构内的物料
        """
        try:
            json_info_material = self.mt_config.get('json_list', json_material_name)
            return json_info_material

        except Exception as e:
            logging.warning(e)

            return None

    def gen_all_advs(self, mtid_list):
        """
        Desc:
            生成所有的广告
        argus：
            mtid_dict
        """
        idkey_str = self.mt_config.get('adv_config', 'idkey')
        no_idkey_str = self.mt_config.get('adv_config', 'no_idkey')
        optional_str = self.mt_config.get('adv_config', 'optional_key')
        byte_key = self.mt_config.get('adv_config', 'byte_key')
        if not idkey_str or not no_idkey_str:
            logging.error("get adv config error, please check.")
            print "Get adv config error, please check. Return!!!"
            return []
        
        idkey_list = idkey_str.split(',')
        no_idkey_list = no_idkey_str.split(',')
        optional_list = optional_str.split(',')

        if len(idkey_list) <= 0:
            logging.error("adv id key length is 0, please check")
            print "adv id key length is 0, please check. Reaturn!!!"
            return []
            
        adv_list = []
        for i in range(len(mtid_list)):
            mt_id = mtid_list[i]
            adv_em = self.gen_one_adv(mt_id, i, idkey_list, no_idkey_list, optional_list, byte_key)
            if adv_em:
                adv_list.append(adv_em)
        
        logging.info("gen adv num [%s]" % len(adv_list))
        print("gen adv num [%s]" % len(adv_list))
        
        return adv_list    

    def gen_one_adv(self, mt_id, adv_index, idkey_list, no_idkey_list, optional_list, byte_key_str):
        """
        Desc:
            生成单条广告
        Argus：
            mt_id,adv_index,idkey_list,no_idkey_list,optional_list,byte_key_str
        """ 
        di_info = self.gen_one_di_info(mt_id, adv_index)
        if not di_info:
            logging.error("gen adv[%s] mt[%s]error, return" % (adv_index, mt_id))
            return None
        
        adv_dict = {}
        adv_dict["di_info"] = di_info

        id_value = 1001 + int(adv_index)
        for idkey in idkey_list:
            id_key = str(idkey)
            adv_dict[id_key] = id_value
        
        for no_idkey in no_idkey_list:      
            tpm_value = self.mt_config.get('no_idkey', no_idkey)
            
            if no_idkey == 'intent_package_info':
                noid_value = json.loads(tpm_value)
                adv_dict["intent_package_info"] = noid_value
            elif no_idkey == 'cyc_time':
                tpm_list = tpm_value.split(',')
                
                cyc_time_list = []
                for cyc_time in tpm_list:
                    cyc_time_list.append(int(cyc_time))
                
                logging.info("cyc_time num: %s" % len(cyc_time_list))
                
                adv_dict["cyc_time"] = cyc_time_list
                    
            elif no_idkey not in byte_key_str:
                noid_value = int(tpm_value)
                adv_dict[str(no_idkey)] = noid_value
         
            else:
                noid_value = str(tpm_value)
                adv_dict[str(no_idkey)] = noid_value
        
        return adv_dict
      
    def gen_one_di_info(self, mt_id, adv_index):
        """
        Desc:
            生成一条广告的di信息
        Argus:
            1. mt_id: 广告mt_id
            2. adv_index： 当前生成的广告在整个广告队列中的序号，为了生成不同的物料
        Return:
            mt_di结构
        """
        mt_config_dict = self._get_mt_config(mt_id)
        
        if not mt_config_dict:
            return None
        
        di_dict = {}
        di_dict["mt_id"] = int(mt_config_dict["real_mt_id"])

        di_info_list = mt_config_dict["di_info_list"]
        for i in range(len(di_info_list)):
            di_value_old = self._get_di_info_material(di_info_list[i])
            if not di_value_old:
                logging.error("gen adv[%s] mt[%s] fail, %s get error, please check mt_info.conf" \
                                % (adv_index, mt_id, di_info_list[i]))
                return None

            if di_info_list[i] == 'title':
                di_value = "%s_%s" % (di_value_old, adv_index)
            else:
                di_value = di_value_old

            di_key = str(di_info_list[i])
            di_dict[di_key] = di_value
        
        di_dict["json"] = self._gen_one_json_info(mt_id, mt_config_dict["json_info_list"], \
                           adv_index, mt_config_dict["picture_num"])

        return di_dict

    def _gen_one_json_info(self, mt_id, json_info_list, adv_index, picture_num):
        """
        Desc：
            生成单个广告的json结构
        Argus：
            json_info_list, adv_index, picture_num
        Return:
            json_dict   
        """
        json_dict = {}
        json_dict["isSmartUrl"] = False

        own_em_list = ['goods_link', 'url_type', 'url', 'app_url', 'doc_id']        
        for json_em in json_info_list:
            if json_em in own_em_list:
                json_value = self.mt_config.get(mt_id, json_em)
                json_dict[json_em] = json_value
            else:
                
                json_value_old = self._get_json_info_material(json_em)
                json_key = str(json_em)

                if not json_value_old:
                    json_dict[json_key] = ""
                    continue  
    
                if json_em == "pictures":
                    picture_dict = []
                    picture_list = json.loads(json_value_old)
                    for i in range(int(picture_num)):
                        picture_tpm = {"image":picture_list[i]}
                        picture_dict.append(picture_tpm)

                    json_dict["pictures"] = picture_dict
            
                elif json_em == "title":
                    json_value = "%s_%s" % (json_value_old, adv_index)
                    json_dict[json_key] = json_value
            
                else:
                    json_dict[json_key] = json_value_old

        json_str = json.dumps(json_dict)
        return json_str
    
