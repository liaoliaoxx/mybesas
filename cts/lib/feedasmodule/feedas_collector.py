# -*- coding:gbk -*-
"""
@author: wuyuanbo
@copyright: Baidu Inc
@data: 2022-11-11
"""
import inspect
from control.plugin.case_detail_collector import CaseDetailCollector


class FeedAsCollector(CaseDetailCollector):
    """
    FeedAs Collector Implement
    """

    def module_conf_function_filter(self, cls, method):
        """
        overwrite module_conf_filter_rule
        """
        cls_name = cls.__name__
        method_name = method.__name__
        if cls_name == 'FeedAsComp':
            if method_name in ('setGflag', 'setConfsValue') or method_name.endswith('Cfmod'):
                return True
        else:
            return False

    def module_dict_function_filter(self, cls, method):
        """
        overwrite module_dict_filter_rule
        """
        cls_name = cls.__name__
        method_name = method.__name__
        mro_tup = inspect.getmro(cls)
        if len(mro_tup) > 1 and mro_tup[1].__name__ == 'CommonDictFile':
            if method_name in ('append', 'appendErrorStr'):
                return True
        if cls_name == 'FeedAsComp':
            if method_name in ('setReloadFile',):
                return True
        else:
            return False

    def stub_function_filter(self, cls, method):
        """
        overwrite stub_filter_rule
        """
        cls_name = cls.__name__
        method_name = method.__name__
        # black common methods
        if method_name in self.shield_common_methods:
            return False

        # Stub set methods
        if cls_name.endswith('StubData'):
            if (method_name.startswith('up') or method_name.startswith('set')) and method_name != 'setBsData':
                return True
        elif cls_name.endswith('Stub'):
            if method_name.startswith('set') or method_name.startswith('up'):
                return True
        elif cls_name == 'Pdsuserqstub':
            if method_name.startswith('set'):
                return True
        else:
            return False