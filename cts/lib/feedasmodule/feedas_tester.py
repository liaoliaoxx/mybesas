# -*- coding:gbk -*-

import lib.commonlib.mytime as mytime
from lib.feedasmodule.feedas_common import *
from lib.feedasmodule.feedas_log import *
import os
import json
import sys
import re
import time
from lib.commonlib.ServerComponent import *
from lib.commonlib.util import checkFileTimeout
from lib.commonlib.filelistutil import revertlist

class FeedAsTester(ServerComponent):
   # def __init__(self,  name, env_path,path="", conf_path="",env_num=0):
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.conf_path = conf_path
        self.env_num = env_num
        if self.path == "":
            self.path = self.env_path+"/feedas/"
        if self.conf_path == "":
            self.conf_path = self.path + "/conf/"
        self.env_num = env_num
        self.conf_file = self.conf_path + "imas_tester.conf"
        self.conf_feedastester = FeedAsConf(self, 'imas_tester.conf', \
                                        path=self.conf_file,env_num=self.env_num)
        self.rollbackdict = {}

        self.input_file = self.path + "input"
        self.result_file = self.path + "result"
        self.query = "鲜花"
        self.setQuery("鲜花")
        self.has_sent = False

    def setQuery(self, query):
        self.query = query
        inputfile = file(self.input_file , 'w')

        inputfile.write(self.query + "\n")
        inputfile.flush()
        inputfile.close()

    def sendReq(self,cmdparam=""):
        port = self.stub["feedas"].getListenPort()
        os.system('rm -f %s/log/debugpf_json.* %s/log/debugpf_json 2>/dev/null' %
                (self.path, self.path))
        cmd_str = "cd " + self.path + " && chmod +x feedas_tester && cat input | ./feedas_tester -p " + str(port) + " " + cmdparam + " > result 2>/dev/null "
        os.system("rm -f "+self.path+"/log/imastester.log*")
        self.stub["feedas"].waiteReload()
        os.system(cmd_str)
        retry = 3
        ret = True
        while (retry>0 and ret==True):
            ret = checkFileTimeout(self.path+"/log/imastester.log.wf", \
                                    "Unable to get response", False,1)
            retry -= 1
        output = file(self.path + "/result")
        self.res = output.read()
        output.close()
        self.has_sent = True
        return self.res

    def getConfValue(self, key, value):
        self.conf_feedastester.getValue(key)

    def setConfValue(self, key, value):
        if not self.rollbackdict.has_key(self.conf_feedastester):
            self.conf_feedastester.backup()
            self.rollbackdict[self.conf_feedastester] = 1
            revertlist.add_file(self.conf_file)
        self.conf_feedastester.setValue(key, value)

    def recover(self):
        for tmp in self.rollbackdict.keys():
            tmp.recover()
        self.rollbackdict = {}
        self.setQuery("鲜花")

    def getQueryResult(self, key):
        """
        返回请求级别结果；
        根据result文件中请求层级信息，key为需要查找的项名称，返回对应项的值（字符串）
        找不到对应项则抛出异常
        """
        key = str(key)
        if not os.path.isfile(self.result_file):
            raise FeedAsModuleError, "result file not exists"
        # 从result文件中解析出请求级别结果，保存到header中
        content = ""
        try:
            infile = open(self.result_file, "r")
            content = infile.read()
            infile.close()
        except BaseException, ex:
            raise FeedAsModuleError, "expected error occur in read result file: " % str(ex)
        content_splices = content.split("====src")
        if len(content_splices) < 1:
            raise FeedAsModuleError, "result file format error"
        header = content_splices[0]
        lines = header.strip().split("\n")
        # 逐行匹配
        for line in lines:
            line = line.strip()
            if line == "":
                continue
            key_values = line.split(":")
            if len(key_values) < 2:
                continue
            conf_key = key_values[0].strip()
            conf_value = key_values[1].strip()
            if conf_key == key:
                return conf_value
        # 找不到，抛出异常
        raise FeedAsModuleError, "key %s not found in result file" % str(key)

    def getSrcResult(self, src_id):
        """
        返回result文件中给定数据源的信息
        返回广告队列，每个广告均为一个dict，包含result文件中广告所有信息
        数据源找不到则抛出异常
        """
        src_info = []
        src_id = int(src_id)
        if not os.path.isfile(self.result_file):
            raise FeedAsModuleError, "result file not exists"
        # 从result文件中解析出请求级别结果，保存到header中
        content = ""
        try:
            infile = open(self.result_file, "r")
            content = infile.read()
            infile.close()
        except BaseException, ex:
            raise FeedAsModuleError, "expected error occur in read result file: " % str(ex)
        content_splices = content.split("====src")
        if len(content_splices) < 1:
            raise FeedAsModuleError, "result file format error"
        # 遍历数据源信息，找到匹配的数据源并解析信息
        for i in range(1, len(content_splices)):
            src_content = content_splices[i].strip()
            src_lines = src_content.split("=========adv")
            if len(src_lines) < 1:
                continue
            src_header = src_lines[0].strip()
            cur_src_id = int(re.search("src_id: (\\d+)", src_header).group(1))
            if cur_src_id != src_id:
                continue
            # 数据源找到，解析广告信息
            for j in range(1, len(src_lines)):
                adv_content = src_lines[j].strip()
                adv_lines = adv_content.split("\n")
                adv_info = {}
                # 遍历广告信息中的每个配置行
                for line in adv_lines:
                    line = line.strip()
                    columns = line.split(":", 1)
                    if len(columns) < 2:
                        continue
                    key = columns[0].strip()
                    value = columns[1].strip()

                    if key == "new_style":
                        try:
                            value = json.loads(value)
                        except Exception as e:
                            pass

                    adv_info[key] = value
                # 将广告队列加入数据源信息中
                src_info.append(adv_info)
            # 返回数据源信息
            return src_info
        # 没有匹配到数据源，抛出异常
        raise FeedAsModuleError, "src_id %d not found in result file" % src_id
