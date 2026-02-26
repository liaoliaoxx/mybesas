#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@author: yangweicheng
@copyright: Baidu Inc
@date: 2024-08-23
"""

class BaseRequest(object):
    """
    Basic request info struct
    """
    param_dict = {}
    def __init__(self):
        self.reset()

    def get(self):
        """
        get request param dict
        """
        return self.param_dict

    def setParam(self, key, val):
        """
        set one param in request
        """
        self.param_dict[key] = val

    def setParams(self, **p_dict):
        """
        set params in request
        """
        for key in p_dict.keys():
            self.setParam(key, p_dict[key])

    def clear(self):
        """
        clear all params
        """
        self.param_dict = {}


    def reset(self):
        """
        reset all params as init
        """
        self.param_dict = {
                "src_num": 1,
                "passport": 987654321,
                "baidu_id": "9EE5CDEAA29D10B31F940C434A447B9D",
                "show_info": "",
                "bes_device_id_list": '['
                    '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d6", "type":1, "crypto":1, "source":1, "ori_type":2},' # device_id
                    '{"id":"8a1234cc-abcd-efgh-b913-cc33dd77c5d5", "type":2, "crypto":1, "source":2},' # oaid
                    '{"id":"898013050989898", "type":3, "crypto":1, "source":2},'  # imei
                    '{"id":"b4447b7de76e3308a244d558a802ca07", "type":4, "crypto":3, "source":1},'  # imei2
                    '{"id":"A377367517B4C7570DE8A5B1EB191DD2", "type":7, "crypto":1, "source":1}' # cuid
                    ']',
                "req_print": "wadptid:555555511118888;wuid:wiaui_1309841333_7833;wosid:1;"\
                    "wbwsver:IE_explorer;wosver:windows;wbwsid:800;wpt:2;cuid:A377367517B4C7570DE8A5B1EB191DD2"
                }
