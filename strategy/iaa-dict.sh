#!/bin/bash

WORK_PATH=`cd $(dirname $0); pwd -P`
DATA_PATH=${WORK_PATH}/data
OUTPUT_PATH=${WORK_PATH}/output

DATE=`date -d "0 days ago" +"%Y%m%d"`
yesterday=`date -d "${DATE} 1 days ago" +"%Y%m%d"`

TURING_FXY='/home/disk1/mengyuwei/meng_program/hadoop-client/turing-client-fxy/hadoop/bin/hadoop'
afs_data_path="afs://cnw-xa-main.afs.baidu.com:9902/user/native-bes-ad/xujiaheng01/data/wz/zongkong/baseinfo.new"

local_data_path=${DATA_PATH}/baseinfo_${DATE}.txt

USERID_OUTPUT_PATH=${OUTPUT_PATH}/iaa_userid_dict_${DATE}.txt
APPSID_OUTPUT_PATH=${OUTPUT_PATH}/iaa_appsid_dict_${DATE}.txt

ONLINE_USERID_DICT="userpath.fxy_turing_online_dict/iaa_userid_dict/iaa_userid_dict.txt"
ONLINE_APPSID_DICT="userpath.fxy_turing_online_dict/iaa_appsid_dict/iaa_appsid_dict.txt"


# 下载数据源到本地
$TURING_FXY fs -get $afs_data_path $local_data_path

# 提取userid和appsid
awk -F'\t' '{print $1}' $local_data_path | sort -u > $USERID_OUTPUT_PATH
awk -F'\t' '{print $2}' $local_data_path | sort -u > $APPSID_OUTPUT_PATH

# 检查userid和appsid的行数是否大于100
userid_row_count=$(wc -l < $USERID_OUTPUT_PATH)
appsid_row_count=$(wc -l < $APPSID_OUTPUT_PATH)

if [ $userid_row_count -ge 100 ] && [ $appsid_row_count -ge 100 ]; then
    echo "Both userid and appsid files have sufficient rows."

    # 上传userid文件到线上词表
    echo "Uploading unique userid file to online dictionary..."
    $TURING_FXY fs -test -e $ONLINE_USERID_DICT
    [ $? -eq 0 ] && $TURING_FXY fs -rm $ONLINE_USERID_DICT && echo "Removed existing userid_dict.txt"
    $TURING_FXY fs -put $USERID_OUTPUT_PATH $ONLINE_USERID_DICT

    # 上传appsid文件到线上词表
    echo "Uploading unique appsid file to online dictionary..."
    $TURING_FXY fs -test -e $ONLINE_APPSID_DICT
    [ $? -eq 0 ] && $TURING_FXY fs -rm $ONLINE_APPSID_DICT && echo "Removed existing appsid_dict.txt"
    $TURING_FXY fs -put $APPSID_OUTPUT_PATH $ONLINE_APPSID_DICT
else
    echo "Error: Either userid or appsid file does not have sufficient rows (>=100)."
fi