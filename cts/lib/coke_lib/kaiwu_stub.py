# -*- coding:utf-8 -*-
##########################################################################
#
# Copyright (c) 2017 Baidu.com, Inc. All Rights Reserved
#
##########################################################################
"""
gen feedcc stub

Authors: zhangqian(zhangqian24@baidu.com)
Date:    2017/10/17 19:58:09
"""
import os
import logging
import json

class KaiwuStub(object):
    """kaiwu桩设置"""
    def __init__(self, stub_path):
        self.stub_path = stub_path
    
    def update_lt_intent_crowds(self, new_intents):
        """
        Argus:
            new_intents:list
        """
        new_str = ""

        with open(self.stub_path) as of:
            while True:
                line = of.readline()
                
                if not line:
                    break
                
                line = line.replace("\n", "")
                line = line.strip()
                
                old_json = json.loads(line, encoding='gbk')
                
                lt_intent_crowds = []
                lt_intent_crowds = old_json["lt_intent_crowds"]
                
                for i in range(len(new_intents)):
                    new_json_i = self.gen_one_intent_json(new_intents[i], i)
                    if new_json_i:
                        lt_intent_crowds.append(new_json_i)
                
                if len(lt_intent_crowds) > 0:
                    old_json["lt_intent_crowds"] = lt_intent_crowds
                    new_str = json.dumps(old_json, ensure_ascii=False)

        if new_str is not "":
            nf = file(self.stub_path, 'w')
            nf.truncate()
            nf.write(new_str)
            nf.close()
            logging.info("update kaiwu stub success!")
            print "update kaiwu stub success!"
    
    def gen_one_intent_json(self, new_intent, index):
        """
        Desc:
            生成一个intent结构
        Argus：
            new_intent, index(int)
        """
        json_dict = {}
        json_dict["tag_id"] = int(new_intent)
        json_dict["weight"] = 1000 + index
        
        return json_dict
        
