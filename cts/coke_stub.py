# -*- coding:utf-8 -*-
##########################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
##########################################################################
"""
gen coke stub

Authors: zhangqian(zhangqian24@baidu.com)
Date:    2017/09/29 19:58:09
"""
import argparse
import ConfigParser
import json
import linecache
import logging
import os
import sys
import shutil
import traceback

import lib.coke_lib.log as log
import lib.coke_lib.kaiwu_stub as kaiwu_stub

if sys.getdefaultencoding() != 'utf-8': 
    reload(sys) 
    sys.setdefaultencoding('utf-8')

class CokeStub(object):
    """生成feedas的全部桩"""
    def __init__(self, conf_file):
        self.conf_file = conf_file
        
        #设置默认值
        self.default_mtid = "16518:1"
        self._init_config()
    
    def _init_config(self):
        """
        Desc:
            读取初始配置
        """
        try:
            cf = ConfigParser.ConfigParser()
            cf.read(self.conf_file)

            self.stub_conf = cf
            
        except ConfigParser.Error as e:
            logging.error(e)
            return False

    def gen_all_stub(self):
        """
        Desc:
            生成所有的stub
        """ 
        cf = self.stub_conf
        
    def update_intentxbox_query_stub(self, new_querys):
        """
        Desc:
            更新intent-model xbox词表的返回，目前只追加intent-model-cuid
        Argus:
            new_querys:query列表，list形式
        """
        xbox_name = 'intent-model-cuid'
        xbox_path = './run_env/feedas/xbm_pb_stub/xbm.info'
        tpm_file = "./xbm.info.new"
        
        is_update = False
        with open(xbox_path, 'r') as xf:
            with open(tpm_file, 'w') as nf:  
                while True:
                    line = xf.readline()
                    if not line:
                        break
                    
                    line = line.replace('\n', '')
                    if xbox_name in line:
                        tpm_line = self.gen_intentxbox_line(line, xbox_name, new_querys)
                        if tpm_line:
                            new_line = tpm_line
                            is_update = True
                    else:
                        new_line = line
                    
                    nf.write("%s\n" % new_line)

        if is_update:
            print("update xbox add query success")
            logging.info("update xbox add query success")
            shutil.move(tpm_file, xbox_path)
        else:
            logging.error("update xbox add query fail")
            print "update xbox add query fail"
       
        if os.path.exists(tpm_file):
            os.remove(tpm_file) 

        return          
    
    def gen_intentxbox_line(self, old_stub_str, xbox_name, new_querys):
        """
        Desc:
            生成xbox新行，xbox在桩中的格式为{"items":[{"intent":"intent-cuid-multi"}]}
        Argus:
            old_stub_str,xbox_name,new_querys
        Return:
            final_stub_str
        """
        stub_str = old_stub_str.replace(xbox_name, "")
        stub_str = stub_str.strip()
        stub_json = json.loads(stub_str, encoding='gbk')
        
        stub_json["status"] = 0
        mapper_result = stub_json["mapper_result"][0]
        mapper_result["result_status"] = 0
        mapper_result["status"] = 0
        
        query_items = []
        for query in new_querys:
            query_json = {"intent": str(query)}
            query_items.append(query_json)
        logging.info("update intent-model-cuid, all query num: %s" % len(query_items))
        mapper_result["result"]["items"] = query_items
        
        stub_json["mapper_result"][0] = mapper_result
        new_stub_str = json.dumps(stub_json, ensure_ascii=False, encoding='gbk').encode('gbk')

        final_stub_str = "%s\t%s" % (xbox_name, new_stub_str)
  
        return final_stub_str

    def update_kaiwu_intent_stub(self, new_intents):
        """更新kaiwu的桩"""
        path_file = 'run_env/feedas/kaiwu_ei_stub/conf/response.dat'
        stub_path = "%s/%s" % (sys.path[0], path_file)
        ks = kaiwu_stub.KaiwuStub(stub_path)
        ks.update_lt_intent_crowds(new_intents)

     
def main():
    """生成feedas桩入口函数"""
    log.init_log("./log/feedas_coke")

    parser = argparse.ArgumentParser()
    parser.add_argument("-v", "--version", \
                       help="show version info", \
                       action="version", version='%(prog)s 1.0')
    parser.add_argument("-q", "--query", \
                            help="trigger query, split as ',' such as:xianhua,mahua", \
                            action="store", dest="new_querys")
    parser.add_argument("-p", "--package", \
                            help="trigger package, split as ',' . such as:1111,2222", \
                            action="store", dest="new_package")
    parser.add_argument("-i", "--intent", \
                            help="trigger intent, split as ',' such as:1000,200", \
                            action="store", dest="new_intent")

    args = parser.parse_args()
    
    new_querys_str = args.new_querys
    new_package_str = args.new_package
    new_intent_str = args.new_intent
    new_mtid_str  = args.new_mtid

    cs = CokeStub("./feedas_coke.conf")
 
    if new_querys_str:
        new_querys = new_querys_str.split(",")
        if len(new_querys) > 0:
            print "Start update stub query, query list:", new_querys
            logging.info("Start update stub query, query list: %s" % new_querys)

            cs.update_intentxbox_query_stub(new_querys)

    if new_package_str:
        new_packages = new_package_str.split(",")
        if len(new_packages) > 0:
            print "Start update stub package, package list:", new_packages
            logging.info("Start update stub package, package list: %s" % new_packages)
    
    if new_intent_str:
        new_intents = new_intent_str.split(",")
        if len(new_intents) > 0:
            print "Start update stub intent, intent list:", new_intents
            logging.info("Start update stub intent, intent list: %s" % new_intents)
            cs.update_kaiwu_intent_stub(new_intents)
    
    
if __name__ == "__main__":
    main()
