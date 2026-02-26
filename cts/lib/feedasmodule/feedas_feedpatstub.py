# -*- coding:gbk -*-
"""
@author: huminyan01
@copyright: Baidu Inc
@date: 2021.04.12
"""
import os
import time
import json
import copy

from control.globals import Global
from lib.feedasmodule.feedas_common import *
from lib.commonlib.ServerComponent import ServerComponent

class FeedpatStubData(object):
    """
    ztc proxy stub data
    """
    ad_name_list = []
    ad_dict_list = []
    ad_row_count = []
    cur_ad_id = 1

    def __init__(self):
        self.ad_name_list = ["id", "products", "failed_reason", "unit_funnels", \
                "meta_error_key", "meta_error_code", "failed_message", "is_at_trigger_unit"]
        self.ad_dict_list = []
        self.ad_json = '{}'
        self.ad_dict = {\
                "status_code": 0,\
                "err_string": "", \
                "product_list": [],\
                "product_set_list": [],\
                "enable_product_bid_ratio": False,\
                "is_ready_for_bda": True,\
                }
        self.ad_dict_base = {\
                "status_code": 0,\
                "err_string": "", \
                "product_list": [],\
                "product_set_list": [],\
                "enable_product_bid_ratio": False,\
                "is_ready_for_bda": True,\
                }
        self.ad_row_count = len(self.ad_dict['product_list'])
        self.cur_ad_id = 1723349

    def updateAd(self, kv_dict):
        """ update Ad """
        ad = self.ad_dict
        for key in kv_dict:
            if key in ad:
                ad[key] = kv_dict[key]
            else:
                raise FeedasModuleError("updateAd: key %s not exits" % key)

    def createAndUpdateAd(self, kv_dict):
        """create and update ad"""
        self.ad_dict['units'].append(copy.deepcopy(self.ad_dict_base))
        self.ad_row_count = len(self.ad_dict['units'])
        ad = self.ad_dict['units'][self.ad_row_count - 1]
        for key in kv_dict:
            if key in ad:
                ad[key] = kv_dict[key]
            else:
                raise FeedasModuleError("updateAd: key %s not exits" % key)

    def loadFromObj(self, obj):
        """ load from obj """
        self.ad_name_list = obj.ad_name_list
        self.ad_dict_list = obj.ad_dict_list
        self.ad_json = obj.ad_json
        self.ad_dict = obj.ad_dict
        self.ad_dict_base = obj.ad_dict_base
        self.ad_row_count = obj.ad_row_count
        self.cur_ad_id = obj.cur_ad_id

    def toString(self):
        """
        将文件内容转换为字符串输出，返回文件内容字符串
        """
        baidu_id = "9EE5CDEAA29D10B31F940C434A447B9D"
        str_content = "%s\t" % baidu_id
        str_content += json.dumps(self.ad_dict, ensure_ascii=False, encoding='gbk').encode('gbk')
        str_content += "\n"
        return str_content

    def saveToFile(self, path):
        """
        将imbs桩数据保存至文件
        """
        self.path = path
        lastTime  = os.path.getmtime(self.path)
        try:
            savefile = file(path + '.bak', "w")
        except:
            raise FeedasModuleError(path + "保存路径不存在")
        savefile.write(self.toString())
        savefile.flush()
        savefile.close()
        os.utime(self.path + ".bak", (lastTime + 1, lastTime + 1))
        os.system("mv " + path + ".bak " + path)
        return True

    def touch(self):
        """touch"""
        ft = os.path.getmtime(self.path) + 1
        t_str = time.strftime('%Y%m%d%H%M.%S', time.localtime(ft))
        cmd_str = "touch -t " + t_str + " " + self.path
        os.system(cmd_str)


class FeedpatStub(ServerComponent):
    """ feedpat stub"""
    def __init__(self, thread_no, env_path, name, env_num=0, conf_path="", path=""):
        ServerComponent.__init__(self)
        self.name = name
        self.env_path = env_path
        self.env_num = env_num
        self.path = path
        if self.path == "":
            self.path = self.env_path + "/feedas/feedpat_stub"
        self.conf_feedpat_stub = FeedAsConf(
                self, 'feedpat_stub.conf',
                path = self.path + "/conf/feedpat_stub.conf",
                env_num = self.env_num)
        self.conf_as_feedpat = FeedAsConf(
                self, 'feedpat_connection.conf',
                path = self.env_path + "/feedas/conf/feedpat_connection.conf",
                env_num = self.env_num)
        self.feedpatstubdata_base = FeedpatStubData()
        self.feedpatstubdata = FeedpatStubData()
        self.feedpatstubdata_path = self.path + "/conf/response.dat"
        self.feedpatstubdata.saveToFile(self.feedpatstubdata_path)

    def setFeedpatData(self, feedpatstubdata):
        """ set data """
        self.feedpatstubdata.loadFromObj(feedpatstubdata)
        self.feedpatstubdata.saveToFile(self.feedpatstubdata_path)

    def setConfValue(self, key, value):
        """ set conf """
        if not self.setconf:
            self.conf_feedpat_stub.backup()
            self.setconf = True
            revertlist.add_file(self.path + "/conf/feedpat_stub.conf")
        self.conf_feedpat_stub.setValue(key, value)

    def setListenPort(self, port):
        """ set listen port """
        self.ListenPort = port
        self.conf_feedpat_stub.setValue("server_port", str(self.ListenPort))
        self.conf_as_feedpat.setValue("port", str(self.ListenPort))

    def getListenPort(self):
        """ get listen port """
        if self.ListenPort == 0:
            self.ListenPort = int(self.conf_feedpat_stub.getValue("server_port"))
        return self.ListenPort

    def getPort(self):
        """ get port """
        return self.port

    #框架在每个case执行前负责调用各个stub的recover方法
    def recover(self):
        """ recover """
        self.feedpatstubdata.loadFromObj(self.feedpatstubdata_base)
        self.feedpatstubdata.saveToFile(self.feedpatstubdata_path)

if __name__ == "__main__":
    feedpatdata = FeedpatStubData()
    feedpatdata.saveToFile('./conf/response.dat')
