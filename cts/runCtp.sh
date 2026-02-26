#!/bin/bash

# Copyright (c) 2018 Baidu.com, Inc. All Rights Reserved
#
# Author: litong08@baidu.com
# Date: 2018-8-21 11:40:33
# Brief:
#   负责调度ctp-client并对返回值进行判断，自动生成time.txt文件等。
# Globals:
#   None
# Arguments:
#   None
# Returns:
#   succ:0
#   fail:1


#################################Function defination#################################

function git_archive() {
   repo=$1
   child_dir=$2
   git archive --format=tar --remote=ssh://git@icode.baidu.com:8235/$repo master $child_dir |  tar xf -
   return $?
}

function get_pid {
    local prog=$1
    local user=$2
    local prog_path=$3
    local ret=2
    local trash_path="/home/$(echo "`whoami`" | awk '{print $1}')/.__trash/"
    if [ ${#prog} -ge 15 ]
    then
        local prog=${prog:0:14}
    fi
    pids=`pgrep $prog -u $user`
    for pid in $pids
    do
        tmp_path=`ls -l /proc/$pid/exe 2>/dev/null | awk '{print $NF}'`
        if [ "$tmp_path" == "$prog_path" ] || [ ! -e $tmp_path ] || [ 0 == `echo $tmp_path | grep -qs $trash_path;echo $?` ]
        then
            echo $pid
            ret=0
        fi
    done
    return $ret
}

# called by mixer/cts/build.sh
function kill_prog() {
    name=$1
    username=$2
    prog_path=$3
    pids=`get_pid $name $username $prog_path`
    echo $pids>/dev/null
    if [ $? -eq 0 ] ;then
        for pid in $pids
        do
        #echo "$name,$pid"
        kill -9 $pid
        done
    fi

}

# called by cts/func.sh:kill_python_prog
function get_python_pid {
    local prog=$1
    local user=$2
    local prog_path=$3
    local ret=2
    local trash_path="/home/$(echo "`whoami`" | awk '{print $1}')/.__trash/"
    pids=`pgrep $prog -u $user`
    for pid in $pids
    do
        tmp_path=`ls -l /proc/$pid/cwd 2>/dev/null | awk '{print $NF}'`
        if [ "$tmp_path" == "$prog_path" ]
        then
            echo $pid
            ret=0
        fi
    done
    return $ret
}

function kill_python_prog() {
    name=$1
    username=$2
    prog_path=$3
    pids=`get_python_pid $name $username $prog_path`
    echo $pids>/dev/null
    if [ $? -eq 0 ] ;then
        for pid in $pids
        do
        echo "$pid"
        kill -9 $pid
        done
    fi
}

# 强烈建议将本脚本在模块的cts目录下执行
readonly SCRIPT_ABS_PATH=$(pwd)
readonly START_TIME=$(date +%s)
 # ctp-client客户端上级目录所在绝对路径
readonly NEW_CTP_ABS_PATH="/${HOME}/new_ctp"
# ctp-client客户端所在绝对路径
readonly CTP_CLIENT_ABS_PATH="${NEW_CTP_ABS_PATH}/ctp-client"

readonly SCRIPT_START_TIME=$(date +%s)
#是否需要更新ctp-client
update_ctpclient_flag=0 

# case分组文件，环境搭建后调用指定接口生成
readonly commandfile="${SCRIPT_ABS_PATH}/run_command"

# 下面都是传递给ctp-server的参数，有一部分是强制不变的，有一部分需要以参数传递进去
readonly source=${SCRIPT_ABS_PATH}
readonly target="${SCRIPT_ABS_PATH}/result"
readonly remoteDir="./result"
readonly installcommand="sh build.sh install"

productline="feed" # 产品线，比如"im"
memlimit="15360,10240,10,200313695" # 最重要的一个参数，直接影响任务执行稳定性&效率，"12240,20480,18,200313695",分别是内存、硬盘、并发数、产品线ID
group="feedas-cts-ctp" # "mixer-cts-ctp"
jobname="feedas-cts-ctp" #  "mixer-cts-ctp"
module_name="feedas" # 模块名，比如"mixer"
mail="zhangpengfei02@baidu.com" # ctp任务执行完毕发送邮件人,比如"litong08@baidu.com"
is_need_timetxt=1  #0或者1，表示是否当任务执行完毕后生成time.txt文件

readonly user="ctp_linux_test"
readonly passwd="ctp_linux_test"
readonly zip="1"
readonly parallel="true"
readonly percasedown="0"
readonly display="true"
readonly debug="false"

############ 返回码定义，只是定义，未必使用。
readonly SUCCESS=0
readonly ERR_DIR_NOT_FOUND=1
readonly ERR_CTP_CLIENT_UPDATE=3
readonly ERR_CTP_RET=5
readonly ERR_CTP_APPLY=21
readonly ERR_CTP_EXECUTE_TM=22
readonly ERR_CASE_ASSERT=255

# Here script begins.
git_archive "baidu/fengchao-qa/cts" "shell_utility.sh"
# shellcheck disable=SC1091
source "./shell_utility.sh"

print_info_msg "[$0] start to run."

[[ ! -d ${NEW_CTP_ABS_PATH} ]] && mkdir -p ${NEW_CTP_ABS_PATH} && print_info_msg "${NEW_CTP_ABS_PATH} doesn't exit,mkdir it."

# 如果version.txt文件不存在，则不能确定当前ctp-client版本，需要更新ctp-client
[[ ! -e "${CTP_CLIENT_ABS_PATH}/conf/version.txt" ]] && update_ctpclient_flag=1 && print_info_msg "need to update ctp-client."

# 获取ctp_client版本号
ctp_version=$(cat "${CTP_CLIENT_ABS_PATH}/conf/version.txt" 2>/dev/null)
print_info_msg "current ctp client version: ${ctp_version}"

[[ "${ctp_version}" != "3.2.2.3" ]] && rm -rf "${CTP_CLIENT_ABS_PATH}" && update_ctpclient_flag=1 && print_info_msg "ctp-client version not equal 3.2.2.3, need to be updated."

if [ ${update_ctpclient_flag} -eq 1 ]; then
    cd ${NEW_CTP_ABS_PATH} || exit ${DIR_NOT_FOUND}
    wget -q ftp://hdc-im.baidu.com:/home/nfs/ecom_im/xts/ctp_client/ctp2.0-client-latest-linux.tar.gz
    if [ $? == 0 ]; then
        tar zxvf ctp2.0-client-latest-linux.tar.gz &> /dev/null
        rm -rf ctp2.0-client-latest-linux.tar.gz
        cd "${SCRIPT_ABS_PATH}" || exit ${DIR_NOT_FOUND}
    else
        print_fatal_msg "update ctp-client ERROR!"
        exit ${ERR_CTP_CLIENT_UPDATE}
    fi
fi

echo "yes" > ${CTP_CLIENT_ABS_PATH}/conf/autoupdate.txt

# TODO-litong08-cts/result目录是否需要待确定
[[ -d ${target} ]] || rm -rf ${target} && mkdir "result"

if [[ ! -e "./run_command" ]];then
    sh build.sh command
fi
print_info_msg "begin to call ctp-client"

sh ${CTP_CLIENT_ABS_PATH}/bin/ctp_run \
-a ${jobname} -T 4 -c ${commandfile} -s ${source} -d ${target} \
-r ${remoteDir} -i "${installcommand}" -u ${user} -p ${passwd} \
-l ${productline} -m ${memlimit} -v ${parallel} -z ${zip} -g ${group} \
-w ${percasedown} -b ${mail} -o ${display} -f ${debug} -n ${module_name} -hidden false \
-exclude "frame/tools/valgrind,frame/tools/codec,frame/tools/python27/lib/python2.7/site-packages, frame/tools/python27/lib/python2.7/email, frame/tools/python27/lib/python2.7/test, frame/lib/commonlib/mapred, frame/lib/commonlib/proto_data_creater"

readonly ctpclient_ret=$?
[[ -d "./log" ]] && rm -rf log && mkdir log
sh build.sh mergeresult

# for statistics added by liyinzhu
if [[ ! -e "./control/distributed/push_data.sh" ]];then
    print_fatal_msg "./control/distributed/push_data.sh doesn't exit, will not upload this job data."
    is_need_push_data=0
else
    exeid=`sh -x ./control/distributed/push_data.sh "baidu/im-as/mixer"`
    is_need_push_data=1
fi

for_ci_ret=0    # 为统计CI稳定性用途的返回值
temp_ret=0

if [ ${ctpclient_ret} -eq 0 ];then  # 正常返回值
    print_info_msg "congratulations! All case pass!"
    for_ci_ret=0
    temp_ret="0"
elif [ ${ctpclient_ret} -eq -4 ];then   # 任务申请失败
    print_fatal_msg "ctp client apply task failed!!!"
    for_ci_ret=21
    temp_ret="1"
elif [ ${ctpclient_ret} -eq -3 ];then   # 任务执行超时
    print_fatal_msg "ctp run task timeout."
    for_ci_ret=22
    temp_ret="1"
else
    for_ci_ret=255
    temp_ret="255"
    print_fatal_msg "some case failed!,please check!"
fi
echo "$temp_ret" > .cts_status_tmp

# for statistics added by yinzhu
if [[ ${is_need_push_data} -eq 1 ]];then
    sh ./control/distributed/push_data.sh "$exeid" "${START_TIME}" "$(date +%s)" "${for_ci_ret}"
else
    print_fatal_msg "./control/distributed/push_data.sh doesn't exit, will not upload this job data."
fi

if [[ ${is_need_timetxt} -eq 1 ]] && [[ -e "./log/result.txt" ]];then
    grep "Case_Name" log/result.txt | grep "Detail" > time.txt
    grep "\.py" log/result.txt | awk -F "\n" '{print "case/"$1}' >> time.txt
    [[ $? == 0 ]] && print_info_msg "generate time.txt file success."
else
    print_info_msg "generate time.txt failed,maybe there is no log/result.txt file?"
fi

exit ${ctpclient_ret}
