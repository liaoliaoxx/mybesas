# -*- coding:gbk -*-
"""
@author: songyunjiao
@copyright: Baidu Inc
@date: 2016.12.04
"""
import os
import time
import json
import subprocess
from lib.commonlib.im_common import *
from lib.commonlib.util import *

class Checker(object):
    """as check模块结果和日志"""
    def __init__(self, env_path, a):
        self.path = env_path + "/feedas/"
        self.expect_fatal = ""

    def saveCheckStr(self, save_file, check_str):
        """保存check字符串到文件"""
        with open(save_file, "w") as f:
            f.write(check_str)
    
    def checkNoticeLogfromRe(self, checkstr="", timeout=20, logpath="/log/feedas.log"):
        """Notice日志:使用正则式check"""
        os.system("rm -f " + self.path + logpath + ".check")
        self.saveCheckStr(self.path + logpath + ".check", checkstr)
        return checkFileTimeout(self.path + logpath, checkstr, True, timeout)

    def checkWfLogfromRe(self, checkstr="", timeout=20, logpath="/log/feedas.log.wf"):
        """WF日志:使用正则式check"""
        os.system("rm -f " + self.path + logpath + ".check")
        self.saveCheckStr(self.path + logpath + ".check", checkstr)
        return checkFileTimeout(self.path + logpath, checkstr, True, timeout)

    def checkNoticeLogfromStr(self, checkstr="", timeout=20, logpath="/log/feedas.log"):
        """Notice日志:直接check 字符串"""
        os.system("rm -f " + self.path + logpath + ".check")
        self.saveCheckStr(self.path + logpath + ".check", checkstr)
        return checkFileTimeout(self.path + logpath, checkstr, False, timeout)
    
    def checkWfLogfromStr(self, checkstr="", timeout=20, logpath="/log/feedas.log.wf"):
        """Wf日志:直接check 字符串"""
        os.system("rm -f " + self.path + logpath + ".check")
        self.saveCheckStr(self.path + logpath + ".check", checkstr)
        return checkFileTimeout(self.path + logpath, checkstr, False, timeout)

    def checkEndlessLoop(self):
        """检查死循环"""
        checkstr = r"\ss=[0-9a-f]+\ssrc=[^\s]+\scmatch=[^\s]+"
        return not checkFileTimeout(self.path + "/log/feedas.log", checkstr, is_re=True, timeout=1)

    def checkFatal(self, checkstr="FATAL", is_re=False, timeout=20):
        """checkFatal"""
        return checkFileTimeout(self.path + "/log/feedas.log.wf", "FATAL", False, 1, True)
        
    def checkTesterOutputfromStr(self, checkstr="", timeout=20):
        """other checker"""
        os.system("rm -f " + self.path + "/result.check")
        self.saveCheckStr(self.path + "/result.check", checkstr)
        return checkFileTimeout(self.path + "/result", checkstr, False, timeout)

    def checkTesterOutputfromRe(self, checkstr="", timeout=20):
        """other checker"""
        os.system("rm -f " + self.path + "/result.check")
        self.saveCheckStr(self.path + "/result.check", checkstr)
        return checkFileTimeout(self.path + "/result", checkstr, True, timeout)
    
    def checkDump(self, file_name, checkstr, timeout=40):
        """other checker"""
        os.system("rm -f " + self.path + "/dump/*.check")
        self.saveCheckStr(self.path + "/dump/" + file_name + ".check", checkstr)
        return checkFileTimeout(self.path + "/dump/" + file_name, checkstr, False, timeout)

    def checkDumpFromRe(self, file_name, checkstr, timeout=40):
        """other checker"""
        os.system("rm -f " + self.path + "/dump/*.check")
        self.saveCheckStr(self.path + "/dump/" + file_name + ".check", checkstr)
        return checkFileTimeout(self.path + "/dump/" + file_name, checkstr, True, timeout)

    def checkMonitorResult(self, checkstr, timeout=40):
        """other checker"""
        os.system("rm -f " + self.path + ".check")
        self.saveCheckStr(self.path + "/dumpresult.check", checkstr)
        return checkFileTimeout(self.path + "/dumpresult", checkstr, False, timeout)

    def checkMonitorResultFromRe(self, checkstr, timeout=40):
        """other checker"""
        os.system("rm -f " + self.path + ".check")
        self.saveCheckStr(self.path + "/dumpresult.check", checkstr)
        return checkFileTimeout(self.path + "/dumpresult", checkstr, True, timeout)

    def getDebugpfOutputJson(self, check_path='', logpath="/log/debugpf_json"):
        """get the json from file"""
        # return: (js, ok)
        # ok is a boolean value indicating if no error occurs and js is valid
        # js is the (sub-)json
        ok = False
        with open(self.path + logpath) as fp:
            js = json.load(fp, 'gbk')
            ok = True
        if not ok:
            return {}, ok
        for node in check_path.split('/'):
            if node == '':
                continue
            if node in js:
                js = js[node]
            else:
                js = {}
                ok = False
                break
        return js, ok

    def checkDebugpfOutputJson(self, check_dict, check_path='', logpath="/log/debugpf_json"):
        """json checker"""
        # check_dict是期望的字典，check_path是要检查的path。
        # 函数仅检查check_path指定的json路径
        # 需按照debugpf风格写check_path，以/开头，不以/结尾
        # 例如 '/feedas_0'

        # 输出文件：
        # .check      期待的字典
        # .path.check 要检查的debugpf输出里的路径
        # .sub        debugpf输出中指定的路径的子json。如果路径不存在那么这个文件不创建

        # save check_dict
        checkfile = self.path + logpath + '.check'
        os.system("rm -f " + checkfile)
        self.saveCheckStr(checkfile, json.dumps(check_dict, encoding='gbk'))
        # save check_path
        checkfile = self.path + logpath + '.path.check'
        os.system("rm -f " + checkfile)
        self.saveCheckStr(checkfile, check_path)
        # load json from given filename, extract the sub-json
        js, ok = self.getDebugpfOutputJson(check_path, logpath)
        if not ok:
            return False
        # save sub-json
        checkfile = self.path + logpath + '.sub'
        os.system("rm -f " + checkfile)
        self.saveCheckStr(checkfile, json.dumps(js, encoding='gbk'))
        # compare by value
        return js == check_dict

    def runcmd_timeout(self, cmd, timeout=30):
        """
        防止引硬盘满等原因调起shell 命令卡死
        """
        proc = subprocess.Popen(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, close_fds=True)
        ret = False
        while True:
            if timeout <= 0:
                os.kill(proc.pid, 9)
                return ret
            if proc.poll() is None:
                timeout = timeout - 1
                time.sleep(1)
                continue
            else:
                ret = proc.returncode
                break

        return ret

