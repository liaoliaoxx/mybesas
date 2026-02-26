#!/bin/bash
source ~/.bashrc

WORK_PATH=`cd $(dirname $0); pwd -P`
MAIN_PATH=${WORK_PATH}/../
DATA_PATH=${WORK_PATH}/data
CI_PATH=${WORK_PATH}/cibiao
SCRIPT_PATH=${WORK_PATH}/scripts
OUTPUT_PATH=${WORK_PATH}/output

DATE=`date -d "0 days ago" +"%Y%m%d"`
HOUR=`date -d "0 hour ago" +"%H"`
MIN=`date -d "0 hour ago" +"%M"`
three_days_ago=`date -d "${DATE} 3 days ago" +"%Y%m%d"`
two_days_ago=`date -d "${DATE} 2 days ago" +"%Y%m%d"`
yesterday=`date -d "${DATE} 1 days ago" +"%Y%m%d"`
last_hour=`date -d "${HOUR} 1 hour ago" +"%H"`
Hi_time=`echo ${DATE}_${last_hour}`

TURING_FXY='/home/disk1/mengyuwei/meng_program/hadoop-client/turing-client-fxy/hadoop/bin/hadoop'
turing_data_path=userpath.iaa_userid_dict/${yesterday}
local_data_path=${DATA_PATH}/iaa_userid_dict_${yesterday}.txt

if [ -s $local_data_path ]; then
    rm $local_data_path
    echo "rm yesterday iaa_userid_dict.txt"
fi


function Sleep_Wait_Path() {
    echo -e "\n-------------------- try test hadoop_path[$1]  --------------------"
    is_succ=0
    COUNT_NUM=60
    for ((i=1;i<=$COUNT_NUM;i++));
    do
        $TURING_FXY fs -test -e $1
        if [ $? -ne 0 ];then
            echo -e "hadoop_path[$1] is not exist, sleep ....."
            sleep 2m
        else
            echo -e "\n-------------------- hadoop_path[$1] is exist !!! --------------------"
            is_succ=1
            break
        fi
    done
    if [ $is_succ -eq 0 ];then
        echo -e "\nhadoop_path[$1] is not exist, break ....."
    fi
}

Sleep_Wait_Path $turing_data_path/_SUCCESS


$TURING_FXY fs -test -e $turing_data_path/_SUCCESS
if [ $? -eq 0 ]; then
    $TURING_FXY fs -getmerge ${turing_data_path} ${local_data_path}
    echo "wget recent iaa_userid_dict raw info."
fi


# 写入线上词表
col=`awk -F'\t' '{print NF}' ${OUTPUT_PATH}/iaa_userid_dict_${DATE}.txt | sort -u | wc -l`
row=`wc -l < ${OUTPUT_PATH}/iaa_userid_dict_${DATE}.txt`
if [ $col -eq 1 ]; then
    if [ $row -ge 100 ]; then
        $TURING_FXY fs -test -e userpath.fxy_turing_online_dict/iaa_userid_dict/iaa_userid_dict.txt
        [ $? -eq 0 ] &&  $TURING_FXY fs -rm userpath.fxy_turing_online_dict/iaa_userid_dict/iaa_userid_dict.txt && echo "rm online dict iaa_userid_dict.txt"
        $TURING_FXY fs -put ${OUTPUT_PATH}/iaa_userid_dict_${DATE}.txt userpath.fxy_turing_online_dict/iaa_userid_dict/iaa_userid_dict.txt
    fi
fi