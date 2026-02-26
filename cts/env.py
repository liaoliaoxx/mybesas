#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: songyunjiao
@copyright: Baidu Inc
@date: 2016.12.04
"""
from lib.feedasmodule.feedas_import import *
import time

class Env():
    """
    env
    """
    cmd_string = "sh autorun.sh -a case/TestStart.py"
    start_all = "sh start.sh"
if __name__ == "__main__":
    env = Env()
    os.system(env.cmd_string)
    os.system(env.start_all)
    print "start env done"
