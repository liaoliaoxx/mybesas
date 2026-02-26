# -*- coding:gbk -*-

import os
import re
import sys
import time

#log日志类
# 在最后的位置进行处理
DEFAULT = 0
#在前一位置进行处理
FATAL = 1
#在后请求日志处理
REQ = 2
class LogAnalysis(object):
    path = ""
    bidinfo = []
    key_list =[]
    log_position = 0
    fatal_position = 0
    req_position = 0
    logs = '' 
    def __init__(self,path):
        self.path = path 
        self.bidinfo = []
        self.log_position = 0
        self.fatal_position = 0
        self.req_position = 0
        self.logs = ''
        
    def clear(self):
        os.system("rm -f " + self.path)
        self.log_position = 0 
        self.fatal_position = 0 
        self.req_position = 0
        self.logs = ''

    def readfile(self):
        if os.path.exists(self.path):
            f=open(self.path)
            self.logs=f.read()
            f.close()
        return self.logs

    def begin(self):
        if os.path.exists(self.path):
            f=open(self.path)
            f.seek(0,os.SEEK_END)
            self.log_position=f.tell()
            f.close()
        else:
            self.log_position=0
            self.pre_position=0
        return self

    def process(self, search=DEFAULT):
        if os.path.exists(self.path):
            f=open(self.path)
            f.seek(0,os.SEEK_END)
            size=f.tell()
            f.close()
            if search == FATAL:
                if size >= self.fatal_position:
                    f=open(self.path)
                    f.seek(self.fatal_position,os.SEEK_SET)
                    self.logs=f.read()
                    self.fatal_position = size
                    f.close()    
                else:
                    f=open(self.path)
                    self.logs=f.read()
                    f.close()
            elif search == REQ:
                if size >= self.req_position:
                    f=open(self.path)
                    f.seek(self.req_position,os.SEEK_SET)
                    self.logs=f.read()
                    self.req_position = size
                    f.close()
                else:
                    f=open(self.path)
                    self.logs=f.read()
                    self.req_position = size
                    f.close()
            else:
                if size >= self.log_position:
                    f=open(self.path)
                    f.seek(self.log_position,os.SEEK_SET)
                    self.logs+=f.read()
                    self.log_position = size
                    f.close()
                else:
                    f=open(self.path)
                    self.logs=f.read()
                    self.log_position = size
                    f.close()
        else:
            self.logs=''
        return self

    def end(self):
        self.logs = ''
        self.log_position = 0
 
    def isContain(self, checkstr):
        if self.logs.find(checkstr) >= 0:
            return True
        else:
            tmpf = file(self.path+".check", "w")
            tmpf.write(self.logs)
            tmpf.close()
            return False

    def isNotContain(self, checkstr):
        return self.logs.find(checkstr) < 0

    def isContainRe(self, checkstr_re):
        ma = re.search(checkstr_re, self.logs)
        if ma:
            return True
        else:
            return False
    
    def isNotContainRe(self, checkstr_re):
        return not self.isContainRe()
