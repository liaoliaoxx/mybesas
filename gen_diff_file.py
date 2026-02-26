#!/usr/bin/env python
# -*- coding: gbk -*-
"""
@File    :   gen_diff_file.py
@Time    :   2024/03/19 15:46:16
@Author  :   duanyifei 
@Version :   1.0
@Desc    :   None
"""

import os
import re
import sys
import json
import logging

LOG_FORMAT = "[%(levelname)s][%(asctime)s-%(filename)s-%(lineno)s] %(message)s"
logging.basicConfig(
    level=logging.DEBUG,
    format=LOG_FORMAT,
)

TASK_ID_FILE = "_task_id.txt"


def gen_diff_file(input_file):
    """
    :param file_name:
    :return:
    """
    logging.info("Start to generate conf_diff and data_diff file")
    data_line = None
    with open(input_file, 'r') as in_file:
        for line in in_file:
            if "taskId" in line:
                data_line = line
                break
    logging.info("data_line: {0}".format(data_line))

    try:
        data_res = json.loads(data_line)["result"]
        task_id = data_res["taskId"]
        task_status = data_res["taskStatus"]
        # IN_QUEUE(0), NEW(1), RUNNING(2), SUCCESS(3), FAIL(4), KILL(5), TIMEOUT(6), LIMITOVER(7), CANCEL(8)
        if task_status <= 3:
            with open(os.path.join("env/test", TASK_ID_FILE), "w") as ti_file:
                logging.info("write taskId: {0}".format(task_id))
                ti_file.write("{0}\n".format(task_id))
        assert task_status == 3, "unexpected taskStatus: {0}".format(task_status)

        conf_data_str = data_res["response"].encode('utf-8')
        conf_data_dict = json.loads(conf_data_str)
    except Exception as e:
        logging.error("response cannot be parsed: {0}".format(e))
        return

    # item: module_pre
    for module_pre in conf_data_dict:
        diff_content = conf_data_dict[module_pre]
        conf_diff_lis, data_diff_lis = {}, {}
        cf_rbs, cf_nf_rbs, df_rbs = [], [], []
        try:
            conf_diff_lis = diff_content["conf_diff_lis"]
            data_diff_lis = diff_content["data_diff_lis"]
            cf_rbs = diff_content["cf_rbs"]
            cf_nf_rbs = diff_content["cf_nf_rbs"]
            df_rbs = diff_content["df_rbs"]
        except Exception as e:
            logging.warning("diff_content cannot be parsed: {0}".format(e))

        # conf_diff
        gen_conf_diff_file(module_pre, conf_diff_lis, cf_rbs, cf_nf_rbs)
        # data_diff
        gen_data_diff_file(module_pre, data_diff_lis, df_rbs)
    return


def gen_conf_diff_file(module_pre, conf_diff_lis, cf_rbs, cf_nf_rbs):
    """
    :param module_pre:
    :return: conf_diff_file
    """
    conf_diff_file = os.path.join("env/test", module_pre + "_conf_diff")
    label_content, label_rb = [], []
    try:
        label_content = conf_diff_lis["label_content"]
        label_rb = conf_diff_lis["label_rb"]
    except Exception as e:
        logging.warning("conf_diff_lis cannot be parsed: {0}".format(e))
        
    with open(conf_diff_file, "w") as cf_file:
        logging.info("start to write into conf_diff...")
        for line in label_content:
            if not line:
                continue
            logging.info("line: {0}".format(line))
            if line.startswith("<"):
                cf_file.write('\n')
                cf_file.write(line)
                cf_file.write('\n')
            else:
                cf_file.write(line)
                cf_file.write('\n')
        cf_file.write('\n')

        latest_rb_num = 0
        for line in label_rb:
            if not line:
                continue
            logging.info("line: {0}".format(line))
            if line.startswith("<"):
                m = re.search(r"^<rb(\d+)>", line)
                if m:
                    if latest_rb_num != 0:
                        cf_file.write("######rb {0} END######\n".format(latest_rb_num))
                    rb_num = int(m.group(1))
                    cf_file.write("\n#####rb {0} START#####\n".format(rb_num))
                    latest_rb_num = rb_num
                cf_file.write(line)
                cf_file.write('\n')
            else:
                cf_file.write(line)
                cf_file.write('\n')
        if latest_rb_num != 0:
            cf_file.write("######rb {0} END######\n".format(latest_rb_num))

        # base
        cf_file.write('\n<base>\n')
        for rb in cf_rbs:
            logging.info("line: {0}".format(rb))
            cf_file.write('INCLUDE rb' + str(rb) + '\n')
        cf_file.write('\n')

        # pft
        cf_file.write('[pft]\n')
        cf_file.write('INCLUDE base\n\n')

        # query-diff
        cf_file.write('[query-diff]\n')
        cf_file.write('INCLUDE base\n')
        cf_file.write('INCLUDE xinxin_nodiff\n')
        for rb in cf_nf_rbs:
            logging.info("line: {0}".format(rb))
            cf_file.write('INCLUDE rb' + str(rb) + '_nodiff\n')
        cf_file.write('\n')

        # query-diff-new
        cf_file.write('[query-diff-new]\n')
        cf_file.write('INCLUDE base\n')
        cf_file.write('INCLUDE xinxin_nodiff\n\n\n')
    return


def gen_data_diff_file(module_pre, data_diff_lis, df_rbs):
    """
    :param module_pre:
    :return: data_diff_file
    """
    data_diff_file = os.path.join("env/test", module_pre + "_data_diff")
    label_content, label_rb = [], []
    try:
        label_content = data_diff_lis["label_content"]
        label_rb = data_diff_lis["label_rb"]
    except Exception as e:
        logging.warning("data_diff_lis cannot be parsed: {0}".format(e))
        
    with open(data_diff_file, "w") as df_file:
        logging.info("start to write into data_diff...")
        for line in label_content:
            if not line:
                continue
            logging.info("line: {0}".format(line))
            if line.startswith("<"):
                df_file.write('\n')
                df_file.write(line)
                df_file.write('\n')
            else:
                df_file.write(line)
                df_file.write('\n')
        df_file.write('\n')

        latest_rb_num = 0
        for line in label_rb:
            if not line:
                continue
            logging.info("line: {0}".format(line))
            if line.startswith("<"):
                m = re.search(r"^<rb(\d+)>", line)
                if m:
                    if latest_rb_num != 0:
                        df_file.write("######rb {0} END######\n".format(latest_rb_num))
                    rb_num = int(m.group(1))
                    df_file.write("\n#####rb {0} START#####\n".format(rb_num))
                    latest_rb_num = rb_num
                df_file.write(line)
                df_file.write('\n')
            else:
                df_file.write(line)
                df_file.write('\n')
        if latest_rb_num != 0:
            df_file.write("######rb {0} END######\n".format(latest_rb_num))

        # base
        df_file.write('\n<base>\n')
        for rb in df_rbs:
            logging.info("line: {0}".format(rb))
            df_file.write('INCLUDE rb' + str(rb) + '\n')
        df_file.write('\n')

        df_file.write('[pft]\n')
        df_file.write('INCLUDE base\n\n')

        df_file.write('[query-diff]\n')
        df_file.write('INCLUDE base\n\n')

        df_file.write('[query-diff-new]\n')
        df_file.write('INCLUDE base\n')
    return


if __name__ == '__main__':
    if len(sys.argv) < 2:
        logging.warning('Usage: python gen_diff_file.py <conf_data_diff_file>')
        exit(1)
    gen_diff_file(sys.argv[1])
