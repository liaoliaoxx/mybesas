#!/usr/bin/env python
# -*- coding:gbk -*-
import os
import sys
import time
import json
import copy
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import *
from lib.commonlib.filelistutil import revertlist

class FeedAsAdrestStubData(object):
    adrest_row_count = 0
    cur_id = 1

    def __init__(self):
        self.adrest_json = '{"res_items":[]}'
        self.adrest_dict = json.loads(self.adrest_json)
        self.adrest_dict_base = {"status":0, "nst_items":[{"mt_id":16524, "json_id":1, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}], "element_item": [{"content": ["title for id1"], "element_id": 1001, "element_sign": 1200874669774958267, "etype": 1, "pic_csid": [], "pics_sign": []}, {"content": ["title for id2"], "element_id": 2001, "element_sign": 1200963730218768818, "etype": 1, "pic_csid": [], "pics_sign": []}, {"content": ["title for id4"], "element_id": 4001, "element_sign": 1201141851106389920, "etype": 1, "pic_csid": [], "pics_sign": []}, {"content": ["title for id5"], "element_id": 5001, "element_sign": 1201230911550200471, "etype": 1, "pic_csid": [], "pics_sign": []}]}
        self.adrest_dict['res_items'].append(self.adrest_dict_base)
        self.adrest_row_count = len(self.adrest_dict['res_items'])
        self.cur_id = 1

    def loadFromObj(self, obj):
        self.adrest_json = obj.adrest_json
        self.adrest_dict = obj.adrest_dict
        self.adrest_dict_base = obj.adrest_dict_base
        self.adrest_row_count = obj.adrest_row_count
        self.cur_id = obj.cur_id

    def setAdRest(self, num, dictlist=[]):
        """
        @param num : 需要设置的广告条数和请求adrest的广告条数保持一致
        @dictlist：列表中存放dict元素，dict中存放相对base需要修改的字段，列表个数或为0，或为num，否则抛出异常
        @return：此次添加是否成功
        @note：setAdRest会先清空所有物料，然后再新增
        """
        #num参数合法性检查
        if (num <= 0) or (len(dictlist) != 0 and len(dictlist) != num):
            raise FeedasModuleError, "num 参数不正确"

        #清除adrest列表
        self.adrest_json = '{"res_items":[]}'
        self.adrest_dict = json.loads(self.adrest_json)
        self.cur_id = 1
        self.adrest_row_count = 0

        for idx_i in range(num):
            tmpdict = {}
            self.adrest_dict['res_items'].append({})
            self.adrest_dict['res_items'][self.adrest_row_count].update(copy.deepcopy(self.adrest_dict_base))

            if len(dictlist) != 0:
                self.adrest_dict['res_items'][self.adrest_row_count].update(**dictlist[idx_i])
            self.cur_id += 1
            self.adrest_row_count += 1

        return True

    def updateAdRestNewStyle(self, index, newstyle_json={}):
        """
        修改单条广告的新样式,从0开始计数
        """
        #index参数合法性检查
        if not isinstance(index, int):
            raise FeedasModuleError, key + "index不是int类型"
        if (index <= 0) or (index >= self.adrest_row_count):
            raise FeedasModuleError, "index参数不正确"
        self.adrest_dict['res_items'][index].update(**newstyle_json)

    def toString(self):
        """
        将文件内容转换为字符串输出，返回文件内容字符串
        """
        str_content = ""
        str_content += json.dumps(self.adrest_dict, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"

        return str_content

    def saveToFile(self, path):
        """
        将adrest桩数据保存至文件
        """

        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise FeedasModuleError, path + "保存路径不存在"

        savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(self.path+".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True

    def touch(self):
        ft = os.path.getmtime(self.path) + 1
        t_str = time.strftime('%Y%m%d%H%M.%S', time.localtime(ft))
        cmd_str = "touch -t " + t_str + " " + self.path
        os.system(cmd_str)

class AdrestStub(ServerComponent):
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/adrest_stub"
        self.conf_adrest_stub = FeedAsConf(self,'adrest_stub.conf', path=self.path + "/conf/adrest_stub.conf", env_num=self.env_num)
        self.fastubdata_base = FeedAsAdrestStubData()
        self.fastubdata = FeedAsAdrestStubData()
        self.fastubdata_path = self.path + "/conf/response.dat"
        self.fastubdata.saveToFile(self.fastubdata_path)
            
    def setFBData(self, fastubdata):
        self.fastubdata.loadFromObj(fastubdata)
        self.fastubdata.saveToFile(self.fastubdata_path)

    def setConfValue(self, key, value):
        if not self.setconf:
            self.conf_adrest_stub.backup()
            self.setconf = True
            revertlist.add_file(self.path + "/conf/adrest_stub.conf")
        self.conf_adrest_stub.setValue(key, value)

    def setListenPort(self, port):
        self.ListenPort = port 
        self.conf_adrest_stub.setValue("server_port", str(self.ListenPort))

    def getListenPort(self):
        if self.ListenPort == 0:
            self.ListenPort = int(self.conf_adrest_stub.getValue("server_port"))
        return self.ListenPort
        
    def getPort(self):
        return self.port

    #框架在每个case执行前负责调用各个stub的recover方法
    def recover(self):
        self.fastubdata.loadFromObj(self.fastubdata_base)
        self.fastubdata.saveToFile(self.fastubdata_path)

if __name__ == "__main__":
    fadata = FeedAsAdrestStubData()
    update_list = [{"nst_items":[{"mt_id":16524, "json_id":1, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}, {"mt_id":16524, "json_id":2, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}, {"nst_items":[{"mt_id":16524, "json_id":3, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}]
    fadata.setAdRest(2, update_list)
    update_item = {"nst_items":[{"mt_id":16524, "json_id":1234, "json":"{'phone':'010-666888','desc':'新样式描述','btntext':'电话咨询'}"}]}
    fadata.updateAdRestNewStyle(1, update_item)
    fadata.saveToFile('./conf/response.dat')
