#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangweicheng
@copyright: Baidu Inc
@date: 2024-08-23
"""

from lib.requestlib.base_request import *

class Request1250(BaseRequest):
    """
    Defalut request of 1250
    """
    def __init__(self):
        self.reset()

    def reset(self):
        """
        reset all params as init
        """
        BaseRequest.reset(self)
        self.setParam("src_id_0", 1250)
        self.setParam("req_num_0", 3)

