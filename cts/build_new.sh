#!/bin/bash
readonly SCRIPT_ABS_PATH=$(pwd)
readonly PRODUCTION_MODULE_PATH='baidu/ecom-release/production'
#调整这段逻辑，在流水线上执行，如果本地则不执行，以优化时长
#if [[ -d ../output/bin/all_stubs ]];then
#   echo "cp all_stubs"
#   cp -rf ../output/bin/all_stubs ../
#fi

function wget_file_retry()
{
    local wget_retry_cmd="$@"
    local retry_num=3
    while [ ${retry_num} -gt 0 ]
    do
        wget ${wget_retry_cmd}
        [[ $? == 0 ]] && return 0
        retry_num=`expr ${retry_num} - 1`
        sleep 2
    done

    return 1
}

function get_xts_package_old()
{
    #获取xts入口脚本
    wget_file_retry "-q http://hdc.baidu-int.com:9119/home/afs/release/hudson/baidu/fengchao-qa/xts/extend.tar -O extend.tar"
    mkdir xts
    mv extend.tar xts
    cd xts
    tar xf extend.tar
    cd ${SCRIPT_ABS_PATH}

}
function get_xts_package()
{
    #下载xts脚本命令
    rm -rf ./xts.tar.gz
    wget -q hdc.baidu-int.com:9119/home/afs/release/hudson/baidu/fengchao-qa/xts/xts.tar.gz
    cd ${SCRIPT_ABS_PATH}
    tar zxvf xts.tar.gz &> /dev/null
    [[ $? != 0 ]] && rm -rf xts.tar.gz
    #移动xts脚本到 cts路径下
    rm -rf frame core lib/commonlib control
    mv xts/frame frame
    mv xts/im/core/control control && mv xts/im/core/lib/commonlib lib/commonlib
    chmod a+x xts/extend/entry/*
    rm -rf xts.tar.gz
}

get_xts_package #获取xts 入口lib
source ${SCRIPT_ABS_PATH}/xts/extend/entry/xts_build_lib.sh

function git_archive() {
    repo=$1
    child_dir=$2
    user=`git config --get remote.origin.url|cut -d@ -f1|awk -F "ssh://" '{print $2}'`
    if [ -z $user ];then
        user=`git config --get user.name`
    fi
    cmd="git archive --format=tar --remote=ssh://git@icode.baidu.com:8235/$repo master $child_dir |  tar xf -"
    [[ ! -z $user && 'sunxiaoyong02' = $user && $repo =~ 'xts' ]] && cmd="git archive --format=tar --remote=ssh://git@icode.baidu.com:8235/$repo sunxiaoyong02 $child_dir |  tar xf -"
    echo $cmd
    eval $cmd
    return $?
}

#搭建base环境
function build_cts_env()
{
    cfont -blue "=============== modulename env install ================" -n
    kill_run_env
    if [ ! -d run_env ]
    then
        mkdir -p run_env/feedas/
    else
        rm -rf run_env/*
    fi
    local root_path=`dirname $PWD `
    #增加该部分逻辑，优化本地测试，并适配流水线逻辑
    all_stub_relative_path="../output/bin/all_stubs" 
    local root_stubs_path=${root_path}"/output/bin/all_stubs"
    if [[ ! -d ${all_stub_relative_path} ]];then
        all_stub_relative_path="../all_stubs"
        root_stubs_path=${root_path}"/all_stubs"
        if [[ ! -d ${all_stub_relative_path} ]];then
            cfont -red "FATAL: all_stub is not exit!!!!" -n
            exit 1
        fi
    fi

    echo "在这里需要下载你的运行环境"

    cp -r base_env/* run_env/feedas
    cd run_env && rm -rf `find -name ".svn"` && cd -
    local ln_or_cp="ln"
    echo "${CONTAINER_ID}" | grep -q "\-xts\.TOOS$"
    if [[ $? -eq 0 ]]; then
        ln_or_cp="cp"
    fi

    (
    [ ! -f "$root_path/output/bin/feedas" ] && echo "not exist feedas" && exit -1
    eval "${ln_or_cp} \"$root_path/output/bin/feedas\" run_env/feedas/feedas"
    chmod +x run_env/feedas/feedas
    )&

    (# copy proxystub到run_env/proxy_stub下
    # cp ${all_stub_relative_path}/feed_proxy_stub run_env/feedas/feed_proxy_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: feed_proxy_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/feed_proxy_stub" ] && echo "not exist feed_proxy_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/feed_proxy_stub\" run_env/feedas/feed_proxy_stub/feed_proxy_stub"
    chmod +x run_env/feedas/feed_proxy_stub/feed_proxy_stub
    )&

    (# copy feedpatstub到run_env/feedpat_stub下
    # cp ${all_stub_relative_path}/feedpat_stub run_env/feedas/feedpat_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: feedpat_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/feedpat_stub" ] && echo "not exist feedpat_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/feed_proxy_stub\" run_env/feedas/feedpat_stub/feed_proxy_stub"
    chmod +x run_env/feedas/feedpat_stub/feed_proxy_stub
    )&


    (#redis stub
    wget_file_retry "-q http://data-im.baidu-int.com:/home/work/var/CI_DATA/im/static/redis_stub/redis_stub.1  -O run_env/feedas/redis_stub/redis_stub"
    if [ $? -ne 0 ]
    then
        cfont -red "FATAL: cannot wget redis stub" -n
        exit 1
    fi
    chmod a+x run_env/feedas/redis_stub/redis_stub )&

    (
    # (cp ${all_stub_relative_path}/client_redis_stub run_env/feedas/redis_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: client_redis_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/client_redis_stub" ] && echo "not exist client_redis_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/client_redis_stub\" run_env/feedas/redis_stub/client_redis_stub"
    chmod +x run_env/feedas/redis_stub/client_redis_stub
    )&

    (
    # (cp ${all_stub_relative_path}/ls_client_redis_stub run_env/feedas/ls_redis_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: client_redis_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/ls_client_redis_stub" ] && echo "not exist ls_client_redis_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/ls_client_redis_stub\" run_env/feedas/ls_redis_stub/ls_client_redis_stub"
    chmod +x run_env/feedas/ls_redis_stub/ls_client_redis_stub
    )&


    (# copy xboxstub到run_env/xbox_stub下
    # cp ${all_stub_relative_path}/xbm_pb_stub run_env/feedas/xbm_pb_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: xbox_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/xbm_pb_stub" ] && echo "not exist xbm_pb_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/xbm_pb_stub\" run_env/feedas/xbm_pb_stub/xbm_pb_stub"
    chmod +x run_env/feedas/xbm_pb_stub/xbm_pb_stub
    )&


    (
    [ ! -f "$root_stubs_path/rtaserver_stub" ] && echo "not exist rtaserver_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/rtaserver_stub\" run_env/feedas/rtaserver_stub/rtaserver_stub"
    chmod +x run_env/feedas/rtaserver_stub/rtaserver_stub
    )&

    (
    [ ! -f "$root_stubs_path/eyeserver_stub" ] && echo "not exist eyeserver_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/eyeserver_stub\" run_env/feedas/eyeserver_stub/eyeserver_stub"
    chmod +x run_env/feedas/eyeserver_stub/eyeserver_stub
    )&

    (
    [ ! -f "$root_stubs_path/new_predictor_stub" ] && echo "not exist new_predictor_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/new_predictor_stub\" run_env/feedas/new_predictor_stub/new_predictor_stub"
    chmod +x run_env/feedas/new_predictor_stub/new_predictor_stub
    )&

    (
    [ ! -f "$root_stubs_path/adrest_stub" ] && echo "not exist adrest_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/adrest_stub\" run_env/feedas/adrest_stub/adrest_stub"
    chmod +x run_env/feedas/adrest_stub/adrest_stub
    )&


   (# copy meta_info_stub到run_env/meta_info_stub下
    # cp ${all_stub_relative_path}/meta_info_stub run_env/feedas/meta_info_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: meta_info_stub is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/meta_info_stub" ] && echo "not exist meta_info_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/meta_info_stub\" run_env/feedas/meta_info_stub/meta_info_stub"
    chmod +x run_env/feedas/meta_info_stub/meta_info_stub
    )&

    (# copy intentservice_stub到run_env/intentservice_stub下
    # cp ${all_stub_relative_path}/intentservice_stub run_env/feedas/intentservice_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: intentservice_stub is not ready!!!!" -n
    #     exit 1
    # fi
    [ ! -f "$root_stubs_path/intentservice_stub" ] && echo "not exist intentservice_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/intentservice_stub\" run_env/feedas/intentservice_stub/intentservice_stub"
    chmod +x run_env/feedas/intentservice_stub/intentservice_stub
    )&

    (# copy pa_jd_updater_stub到run_env/pa_jd_updater_stub下
    # cp ${all_stub_relative_path}/pa_jd_updater_stub run_env/feedas/pa_jd_updater_stub/
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: pa_jd_updater_stub is not ready!!!!" -n
    #     exit 1
    # fi
    [ ! -f "$root_stubs_path/pa_jd_updater_stub" ] && echo "not exist pa_jd_updater_stub" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/pa_jd_updater_stub\" run_env/feedas/pa_jd_updater_stub/pa_jd_updater_stub"
    chmod +x run_env/feedas/pa_jd_updater_stub/pa_jd_updater_stub
    )&

    (# copy driver(tester)到run_env/tester下
    # cp -f ${all_stub_relative_path}/mixer_tester run_env/feedas/feedas_tester
    # if [ $? -ne 0 ]
    # then
    #     cfont -red "FATAL: feed-tester is not ready!!!!" -n
    #     exit 1
    # fi 
    [ ! -f "$root_stubs_path/mixer_tester" ] && echo "not exist feed-tester" && exit -1
    eval "${ln_or_cp} \"$root_stubs_path/mixer_tester\" run_env/feedas/feedas_tester"
    chmod +x run_env/feedas/feedas_tester
    )&
    wait 

    # copy 并行环境
    if [ $ENV_NUM -ne 0 ]
    then
        echo "build multi env"
        mkdir -p ${PWD}/run_env/1
        mv -f ${PWD}/run_env/feedas/ ${PWD}/run_env/1/

        for ((i=2; i<=$ENV_NUM; i=i+1))
        do
            cp -rf ${PWD}/run_env/1 ${PWD}/run_env/$i
        done
    fi

    #rm -rf lib/translate_scripts && git_archive $PRODUCTION_MODULE_PATH "ci_script/translate_scripts" > /dev/null && mv ci_script/translate_scripts lib/translate_scripts
    cd lib/translate_scripts
    chmod +x cfmod.as
    cd $SCRIPT_ABS_PATH

    cfont -blue "=========== finish modulename env install =============" -n
}

main $@ #调用xts_build_lib.sh的main方法使用通用环境搭建流程搭建测试环境
