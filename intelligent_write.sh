#!/bin/bash
#
# copyright (c) 2020 Baidu.com, Inc. All Rights Reserved
#
# Author: wangchuanwen@baidu.com
# Date: 2020/03/01
# Brief:
#   intelligent write case script.
# Globals:
#   None
# Arguments:
#   None
# Returns:
#   succ:0
#   fail:1

# TODO
# 1.cppcheck升级
# 2.shixue01开发智能策略

readonly TIMESTAMP=$(date +%s)
readonly HOME_FILE_NAME_FOR_AUTO_WRITE="${HOME}/${TIMESTAMP}_auto_write"
rm -rf ${HOME}/*_auto_write
mkdir ${HOME_FILE_NAME_FOR_AUTO_WRITE}

HAS_DYNC=0
CUR_PATH=$(pwd)
function check_hdc()
{
    [[ ! -e hdc ]] && wget hdc.baidu-int.com:9119/home/nfs/release/hdc
    chmod a+x hdc
    return 0
}

function parse_json(){
    echo "${1//\"/}" | sed "s/.*$2:\([^,}]*\).*/\1/"
    return 0
}

function print_info_msg(){
    echo "[INFO] [$(date +%T)]$1"
    return 0
}

function print_fatal_msg(){
    echo "[FATAL] [$(date +%T)]$1"
    return 0
}
#######################################
# Brief:
#   interact with cppcheck
# Arguments:
#   diff_code
# Output:
#   funclist
#######################################
function interact_with_cppcheck(){
    cd ${HOME_FILE_NAME_FOR_AUTO_WRITE} || exit 1
    print_info_msg "begin to download cppcheck"
    check_hdc
    ./hdc -get hdc-im.baidu.com:/home/afs/ecom_im/xts/CO/${module_path}/time.info .
    ./hdc -get hdc-im.baidu.com:/home/afs/ecom_im/xts/xts_release/case_select/new_cppcheck.tar .
    rm -rf cppcheck-client
    tar xvf new_cppcheck.tar &> /dev/null
    rm -f new_cppcheck.tar
    echo "[BRANCHSELECT]" >> cppcheck-client/conf/cts_branch_info.conf
    echo "@branch_prefix : g_switches_on" >> cppcheck-client/conf/cts_branch_info.conf
    
    cur_path_new=$(echo ${CUR_PATH}|sed 's:\/:\\\/:g')
    sed -i "s/^/${cur_path_new}\//g" diff_file
    rm -f result.json
    sh cppcheck-client/script/casename.sh "$(pwd)" "check_branch_info.conf" "" "" "$(cat diff_file)" "-U g_switches_on"
    [[ ! -s result.json ]] && print_fatal_msg "cppcheck error" && exit 1
    touch cts_path_line_add.conf
    # 解析result.json获取上一个分支或函数
    rm -f branch_position.txt && touch branch_position.txt
    for dync in $(echo $dync_name|awk -F '[ ,]' '{for(i=1;i<=NF;i++) print $i}')
    do
        grep -n -w $dync result.json > dync_line
        [[ ! -s dync_line ]] && continue
        while read -r line
        do
            local cur_func_name=$(parse_json "$line" "function_name")
            local line_num=$(echo $line|cut -f1 -d:)
            local file_name=$(parse_json "$line" "file_name")
            local start_line=$(parse_json "$line" "start")
            if [[ $file_name == $last_file_name ]];then
                echo -n ${start_line}, >> branch_position.txt
            else
                echo -n $'\n'${file_name} ${start_line}, >> branch_position.txt
            fi
            last_file_name=$file_name
            if [[ $line_num -ne 1 ]];then
                local last_line=$(sed -n $(($line_num-1))p result.json)
                local last_func_name=$(parse_json "$last_line" "function_name")
                local last_file_name=$(parse_json "$last_line" "file_name")
                local last_decision_name=$(parse_json "$last_line" "decision")
                [[ "$cur_func_name" == "$last_func_name" ]] && {
                    echo $last_decision_name >> funclist_add.txt
                    HAS_DYNC=1
                } || {
                    echo $cur_func_name >> funclist_add.txt
                }
            else
                echo $cur_func_name >> funclist_add.txt
            fi
        done < dync_line 
    done
    sed -i '1d' branch_position.txt
    cd $CUR_PATH 
    handler_plugin
    mv $HOME_FILE_NAME_FOR_AUTO_WRITE ./ 
    tar -cf ${TIMESTAMP}_auto_write.tar ${TIMESTAMP}_auto_write
    result_path=$(echo $module_path | sed 's/\//__/g')
    file_path="hdc-im.baidu.com:/home/afs/ecom_im/xts/case_select_online/$result_path/${TIMESTAMP}_auto_write.tar"
    check_hdc
    ./hdc -put -p CAPHI2008 ${TIMESTAMP}_auto_write.tar hdc-im.baidu.com:/home/afs/ecom_im/xts/case_select_online/$result_path/
    [[ $? -ne 0 ]] && "hdc put failed" && exit 1
    interact_with_kirin "$module_path" "$file_path"
    return 0
}

#######################################
# Brief:
#   interact with kirin
# Arguments:
#   funclist
# Output:
#   case_list_file
#######################################
function interact_with_kirin(){
    local module=$1
    local file_path=$2
    check_hdc
    ./hdc -get hdc-im.baidu.com:/home/hdc/ecom_im/xts/xts_release/case_select/case_select_online_new.py ./
    python case_select_online_new.py "{\"module\":\"$module\",\"repo_addr\":\"$file_path\",\"stage\":\"autowrite\"}"
    if [[ $? -ne 0 ]];then
        python case_select_online_new.py "{\"module\":\"$module\",\"repo_addr\":\"$file_path\",\"stage\":\"autowrite\"}"
        [[ $? -ne 0 ]] && print_fatal_msg "Failed to interact the kirin" && delete_useless_output && exit 1
    fi
    case_dir=`cat caselist.txt`
    rm -f auto_gen_case.txt
    wget $case_dir -O auto_gen_case.txt
    ./hdc -rmr -p CAPHI2008 $file_path
    return 0
}

#######################################
# Brief:
#   interact with intelligence
# Arguments:
#   case_list_file
# Output:
#   final_case
#######################################
function interact_with_intelligence(){
    cd $CUR_PATH
    local user_name=`git config user.name`
    local refer_code="["
    local case_list="["
    local code_file="{"
    if [[ -s ${TIMESTAMP}_auto_write/funclist_add.txt ]];then
        while read -r line
        do
            #refer_code=${refer_code}"\\\\\"${line}\\\\\","
            refer_code=${refer_code}"\"${line}\","
        done < ${TIMESTAMP}_auto_write/funclist_add.txt
        refer_code=$(echo ${refer_code}|sed 's/,$//g')
    fi
    if [[ -s auto_gen_case.txt ]];then
        while read -r line
        do
            #case_list=${case_list}"\\\\\"${line}\\\\\","
            case_list=${case_list}"\"${line}\","
        done < auto_gen_case.txt
        case_list=$(echo ${case_list}|sed 's/,$//g')
    fi
    if [[ -s ${TIMESTAMP}_auto_write/branch_position.txt ]];then
        while read -r line
        do
            file=$(echo $line|awk '{print $1}')
            line_num=$(echo $line|awk '{print $2}')
            line_num=$(echo $line_num|sed 's/,$//g')
            #code_file=$code_file"\\\\\"${file}\\\\\":[$line_num],"
            code_file=$code_file"\"${file}\":[$line_num],"
        done < ${TIMESTAMP}_auto_write/branch_position.txt
        code_file=$(echo $code_file|sed 's/,$//g')
    fi
    refer_code=${refer_code}"]"
    case_list=${case_list}"]"
    code_file=${code_file}"}"
    #req="{\"module_name\":\"${module_path}\",\"user_name\":\"${user_name}\",\"code_file\":\"$code_file\",\"refer_code\":\"${refer_code}\",\"case_list\":\"${case_list}\",\"rec_num\":1}"
    req="{\"module_name\":\"${module_path}\",\"user_name\":\"${user_name}\",\"code_file\":$code_file,\"refer_code\":${refer_code},\"case_list\":${case_list},\"rec_num\":1}"
    parse_param_for_kirin "$req"
    curl -X POST -s -H "Content-type:application/json" -d "${kirin_request}" "http://kirin.baidu-int.com/api/tool/210511" > ${TIMESTAMP}_auto_write/ret_file
    local ret_message=$(cat ${TIMESTAMP}_auto_write/ret_file | python_parse_json "['message']" )
    if [[ ${ret_message} != "success" ]];then
        echo "request kirin_intelligence failed."
        return 1
    else
        local ret_taskId=$(cat ${TIMESTAMP}_auto_write/ret_file | python_parse_json "['result']['taskId']")
        if [[ -z ${ret_taskId} ]];then
            echo "request kirin_intelligence failed."
            return 1
        else
            echo "task id is ${ret_taskId}"
            interval=5
            for((i=1;i<=60;i+=interval))
            do
                curl -X GET -s "http://kirin.baidu-int.com/api/task/${ret_taskId}" > ${TIMESTAMP}_auto_write/ret_file
                ret_response=$(cat ${TIMESTAMP}_auto_write/ret_file | python_parse_json "['result']['response']")
                if [[ ${ret_response} == "None" ]];then
                    echo "waiting kirin res"
                elif [[ $(echo $ret_response | python_parse_json "['message']") != "success" ]];then
                    echo "request kirin_intelligence failed."
                    return 1
                else
                    best_case=$(echo $ret_response | python_parse_json "['result']['best_case'][0]")
                    echo "best_case is $best_case"
                    [[ -n best_case ]] && echo case/$best_case > auto_gen_case.txt
                    break
                fi
                sleep $interval
            done
        fi
    fi
    cd -
    return 0
}

#######################################
# Brief:
#   handler plugin
# Arguments:
#   None
# Output:
#   plugin_name
#######################################
function handler_plugin(){
    cd $CUR_PATH
    strategy_plugin=$(git diff $command cts/base_env/conf/strategy_plugin.conf|grep "^+" | grep "plugin_name")
    style_plugin=$(git diff $command cts/base_env/conf/style_plugin.conf|grep "^+" | grep "plugin_name")
    if [[ -n $strategy_plugin ]];then
        grep "plugin_name" cts/base_env/conf/strategy_plugin.conf > $HOME_FILE_NAME_FOR_AUTO_WRITE/strategy_plugin
        for plugin_name in `echo "$strategy_plugin"|awk -F ":" '{print $2}'`
        do
            plugin_line_num=$(grep -w -n ${plugin_name} $HOME_FILE_NAME_FOR_AUTO_WRITE/strategy_plugin|awk -F ":" '{print $1}')
            next_plugin_name=$(sed -n $(($plugin_line_num+1))p $HOME_FILE_NAME_FOR_AUTO_WRITE/strategy_plugin|awk -F ":" '{print $2}')
            echo "feed::feedas::${next_plugin_name#* }" >> $HOME_FILE_NAME_FOR_AUTO_WRITE/funclist_add.txt
        done
    fi
    if [[ -n $style_plugin ]];then
        grep "plugin_name" cts/base_env/conf/style_plugin.conf > $HOME_FILE_NAME_FOR_AUTO_WRITE/style_plugin
        for plugin_name in `echo "$style_plugin"|awk -F ":" '{print $2}'`
        do
            plugin_line_num=$(grep -w -n ${plugin_name} $HOME_FILE_NAME_FOR_AUTO_WRITE/style_plugin|awk -F ":" '{print $1}')
            next_plugin_name=$(sed -n $(($plugin_line_num+1))p $HOME_FILE_NAME_FOR_AUTO_WRITE/style_plugin|awk -F ":" '{print $2}')
            echo "feed::feedas::${next_plugin_name#* }" >> $HOME_FILE_NAME_FOR_AUTO_WRITE/funclist_add.txt
        done
    fi
    return 0
}
#######################################
# Brief:
#   gen_json_req_for_kirin
# Arguments:
#   ori_req_str
# Output:
#   kirin_req
#######################################
function parse_param_for_kirin(){
    local json_string=$1
    local json_string=`echo ${json_string} | sed 's#"#\\\\\\"#g'`
    kirin_request="{\"parameter\": \"${json_string}\",\"name\": \"wangchuanwen\",\"token\": \"08be526d9d2e4b429bfb200b882c06ee\",\"callback\": \"\"}"
    return 0
}
function python_parse_json(){
    local args=$@
    python -c "import json;import sys;obj=json.load(sys.stdin);print obj$args"
    return 0
}
#######################################
# Brief:
#   search last modify case
# Arguments:
#   last dync
# Output:
#   last modify case
#######################################
function search_case(){
    local dync_name=$1
    print_info_msg "last branch is $dync_name"
    [[ -z $dync_name ]] && {
        print_fatal_msg "invaild output,please check"
        delete_uselest_output
        exit 1
    }
    cd $CUR_PATH
    touch ${TIMESTAMP}_auto_write/last_modify_case
    local commit_id=$(git blame ${conf_file} | grep -w "DYNC_$dync_name" | awk '{print $1}'|head -n 1)
    local last_python_file=$(git show $commit_id --name-status |grep \.py$ | awk '{print $2}')
    local full_case_name=""
    [[ -z $last_python_file ]] && return 0
    for py_name in $(echo $last_python_file)
    do
        last_added_test=$(git show $commit_id $py_name|grep "def test"|grep -v "#"|awk -F '[ (]+' '{print $3}')
        [[ -z $last_added_test ]] && continue
        for test_name in $(echo $last_added_test)
        do
            full_case_name=$(echo $py_name|awk -F "cts/" '{print $2}'):${test_name}
            echo $full_case_name >> ${TIMESTAMP}_auto_write/last_modify_case
        done
    done
    return 0
}

function delete_useless_output(){
    cd ${CUR_PATH}
    rm -rf $HOME_FILE_NAME_FOR_AUTO_WRITE 
    rm -rf ${TIMESTAMP}_auto_write
    rm -f ${TIMESTAMP}_auto_write.tar
    rm -f ${CUR_PATH}/case_select_online_new.py
    rm -f ${CUR_PATH}/caselist.txt
    return 0
}
# main function
function main(){
    git diff $command --name-status | egrep -w "^A|^M" | awk -F " " '{print $2}' | egrep -w "cpp$|h$" > $HOME_FILE_NAME_FOR_AUTO_WRITE/diff_file
    interact_with_cppcheck
    [[ ! -s auto_gen_case.txt ]] && delete_useless_output && exit 0
    # 如果auto_gen_case.txt只有一个case,直接返回
    local select_case_num=$(cat auto_gen_case.txt |wc -l)
    local select_case=$(cat auto_gen_case.txt)
    [[ $select_case_num -eq 1 ]] && delete_useless_output && exit 0
    [[ $HAS_DYNC -eq 0 ]] && {
        interact_with_intelligence
        delete_useless_output
        exit 0
    }
    cd ${CUR_PATH}/${TIMESTAMP}_auto_write || exit 1
    cat funclist_add.txt | sed 's/~~~//g' | sed 's/&&/\ \n/g' | sed 's/||/\ \n/g' | sed 's/(//g' | sed 's/)//g'| sed 's/ //g' | sed 's/0_//g' > decision_list
    grep "g_switches_on" decision_list |sort -u > dync_list
    sed -i "s/g_switches_on//g" dync_list
    cd ${CUR_PATH}
    while read -r line
    do
        search_case $line 
    done < ${TIMESTAMP}_auto_write/dync_list
    
    local last_case_num=$(cat ${TIMESTAMP}_auto_write/last_modify_case | wc -l)
    local last_case=$(cat ${TIMESTAMP}_auto_write/last_modify_case)
    if [[ $last_case_num -eq 0 ]];then
        interact_with_intelligence
    elif [[ $last_case_num -eq 1 ]];then
        [[ $(grep $last_case auto_gen_case.txt) != "" ]] && {
            cp ${TIMESTAMP}_auto_write/last_modify_case ./auto_gen_case.txt
        } || {
            interact_with_intelligence
        }
    else
        cp auto_gen_case.txt auto_gen_case.txt.bak
        for case_name in $(echo "$select_case")
        do
            if [[ $(grep $case_name ${TIMESTAMP}_auto_write/last_modify_case) != "" ]];then
                break
            else
                case_name_new=`echo $case_name | sed 's:\/:\\\/:g'`
                sed -i "/^${case_name_new}/d" ./auto_gen_case.txt
            fi
        done
        local final_case_num=$(cat auto_gen_case.txt | wc -l)
        if [[ $final_case_num -eq 0 ]];then
            mv auto_gen_case.txt.bak auto_gen_case.txt
            interact_with_intelligence
            delete_useless_output
        elif [[ $final_case_num -eq 1 ]];then
            delete_useless_output
            exit 0
        else
            interact_with_intelligence
            delete_useless_output
            exit 0
        fi
    fi
    return 0
}

# 主流程
module_path=$1
dync_name=$2
conf_file=$3
[[ -z $conf_file ]] && conf_file="cts/base_env/conf/switches.conf"
print_info_msg "module_path is $module_path"
print_info_msg "dync_name is $dync_name"
print_info_msg "conf_file is $conf_file"
command="origin/master"
if [[ "$AGILE_PIPELINE_NAME" == "MasterPipeline" && "$module_path" == "baidu/native-ads/feedas" ]];then
    command="${AGILE_OLD_REVISION} ${AGILE_REVISION}"
fi
[[ -z $module_path || -z $dync_name || -z $conf_file ]] && print_fatal_msg "param is invalid,please check" && exit 1
main
