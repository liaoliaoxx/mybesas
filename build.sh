#!/bin/sh

CUR_CITOOLS="../../../baidu/fengchao-qa/citools"
PATH_CITOOLS=${CUR_CITOOLS}
# 获取citools

# git clone citools
function get_git_citools
{
    ret=1
    git_user_name=`git config --get remote.origin.url|cut -d@ -f1|awk -F "ssh://" '{print $2}'`
    if [ -z $git_user_name ];then
        git_user_name=`git config --get user.name`
    fi

    if [ -d $CUR_CITOOLS ];then
        cd $CUR_CITOOLS
        git fetch --all &>/dev/null
        git reset --hard origin/master &>/dev/null
        ret=$?
        cd -
    fi

    if [ $ret -ne 0 ];then
        rm -rf $CUR_CITOOLS
        git clone --depth=1 ssh://${git_user_name}@icode.baidu.com:8335/baidu/fengchao-qa/citools $CUR_CITOOLS 
        ret=$?
    fi

    return $ret
}

get_git_citools
[[ $? -ne 0 ]] && echo "get baidu/fengchao-qa/citools failed" && exit 1
source $CUR_CITOOLS/lib/localbuild_lib.sh
#source $CUR_CITOOLS/lib/xts_cov_lib.sh
source $CUR_CITOOLS/lib/common_lib_fae.sh
source $CITOOLS/fengchao_launch/fengchao_launch.sh
SOURCE_CODE_PATH="baidu/native-ads/besas/framework/src/,baidu/native-ads/besas/framework/include/,baidu/native-ads/feed/besas/strategy/src/,baidu/native-ads/besas/strategy/include/,baidu/native-ads/besas/tools/src/,baidu/native-ads/besas/tools/include/"
##### end #####################################################################

#build.sh相关参数初始化
#need change
COVMODULEID=2312
SVN_PATH="baidu/native-ads/besas"
# SRC_CODE_DIR="${SVN_PATH}/framework ${SVN_PATH}/fugue-lite ${SVN_PATH}/predictor ${SVN_PATH}/simulator ${SVN_PATH}/strategy ${SVN_PATH}/tools"
SRC_CODE_DIR=`find -name *.cpp | awk -F '/' '{print $2}' | uniq | grep -v -w -E "sa|unittest|stub_tools" | sed "s#^#${SVN_PATH}/#g" | tr "\n" " "`
quick_builds=hdc-im.baidu.com:/home/hdc/ecom_im/hudson/CI/hudson/jobs/

#退出信号捕捉处理
trap_exit "feedas"

#build.sh相关变量和环境变量初始化
build_arr_init $@

#上传到HDFS的全局变量
QUICK_TO_HDFS_FILES=(
"env"
"output"
# "all_stubs"
)

#local build 性能 或 压力测试 大数据对比 邮件发送人列表
LOCAL_OPT_PFT_BDA_OWNER="zhangpengfei02"

readonly SCRIPT_ABS_PATH_MODULE=$(pwd)

function clean_test_output()
{
    rm -rf output/bin/all_stubs

    find output/env/test \( -name "*.diff" -or -name "*.diff.md5" \) -exec rm -rf {} \;

    # for put_output_to_hdfs()
    if [[ -d output/env ]]; then
        # override env, because ebt v0 use env, not output/env
        rm -rf env
        cp -r output/env .
    fi
    rm -rf tools             # not upload tools

    return 0
}

#TODO:获取quick上构建的对应产出
function cp_agile_output_to_output
{
    cp -r agile_output/output ./
    mv output/bin/all_stubs ./
    return 0
}

function intelligent_case_select_new
{
    get_toos_time
    cd ${SCRIPT_ABS_PATH_MODULE}
    rm -f hdc && wget http://hdc.baidu-int.com:9119/home/nfs/release/hdc 2>/dev/null
    chmod a+x hdc
    ./hdc -get hdc-im.baidu.com:/home/hdc/ecom_im/xts/xts_release/case_select/sa_select_case.sh ./
    sh sa_select_case.sh $SVN_PATH
    git_archive "baidu/fengchao-qa/cts" "execute_case.sh" && chmod a+x "./execute_case.sh"
    sh execute_case.sh $SVN_PATH
    cts_ret=$?
    return $cts_ret
}

function intelligent_case_select
{
    cd ${SCRIPT_ABS_PATH_MODULE}
    rm -f hdc && wget http://hdc.baidu-int.com:9119/home/afs/release/hdc 2>/dev/null
    chmod a+x hdc
    ./hdc -get hdc-im.baidu.com:/home/hdc/ecom_im/xts/xts_release/case_select/sa_select_case.sh ./
    sh sa_select_case.sh ${SVN_PATH}
    to_run_case=$(cat ./uniq_final_cases.txt)
    if [ "x${to_run_case}" == "x" ]; then
        mkdir -p cts
        touch cts/ctp.log
        echo "no case to run" >cts/ctp.log
        exit 0
    fi
}

#TODO:更新记录time.txt for ctp/toos
function update_toos_time
{
    cd ${SCRIPT_ABS_PATH_MODULE}/cts/tools
    rm -rf time.txt
    cp ../log/result.txt ./ -f
    awk '{print "case/"$0}' result.txt > time.txt
    [[ -f hdc ]] && rm -rf hdc
    wget -c http://hdc.baidu-int.com:9119/home/nfs/release/hdc -O hdc 2>/dev/null
    chmod a+x hdc
    mkdir baidu__native-ads__besas
    mv time.txt baidu__native-ads__besas
    ./hdc -put -p CAPHI2008 baidu__native-ads__besas/ hdc-im.baidu.com:/home/nfs/ecom_im/xts/case_time/
    rm -rf baidu__native-ads__besas
    cd ${SCRIPT_ABS_PATH_MODULE}
}
function get_toos_time
{
    cd ${SCRIPT_ABS_PATH_MODULE}/cts/tools
    [[ -f hdc ]] && rm -rf hdc
    wget -c http://hdc.baidu-int.com:9119/home/nfs/release/hdc -O hdc 2>/dev/null
    chmod a+x hdc 
    ./hdc -get hdc-im.baidu.com:/home/nfs/ecom_im/xts/case_time/baidu__native-ads__besas/time.txt ./
    cd ${SCRIPT_ABS_PATH_MODULE}
}

function cp_publish_output
{
    cd ${SCRIPT_ABS_PATH_MODULE}
    mv output/bin/all_stubs ./
    return 0
}

function clear_included_label() {
    [[ ! -f $1 || -z $2 ]] && echo "$FUNCNAME 目标文件为空或者未指定标签." && return 1
    local t_file=$1
    local label=$2
    echo "[$FUNCNAME] START TO CLEAN.target file[$t_file],label[$label]"
    local line_nums=$(grep -n "^ *INCLUDE .*$label *$" $t_file | awk -F":" '{print $1}')
    [[ -z $line_nums ]] && echo "[$FUNCNAME] The label[$label] was not included in file[$t_file]" && return 1
    local len=$(echo $line_nums | awk '{print NF}')
    echo "[$FUNCNAME] label at lines:"; echo "$line_nums"
    # 逐行清理
    local i=0
    for line in $line_nums
    do   
        # -i的原因:前面每删除一行，则后面的每行就往前了一行
        sed -i "$(( line - i ))d" $t_file
        ((i++))
    done 
    echo "[$FUNCNAME] CLEAN END."
    return 0
}

function git_archive()
{
    repo=$1
    child_dir=$2
    git archive --format=tar --remote=ssh://git@icode.baidu.com:8235/$repo master $child_dir | tar xf -
    return $?
}

function get_allflow_rbnumber()
{
    commitid=$1
    git_user_name=""
    if [ -n ${AGILE_TRIGGER_USER} ];then
        git_user_name=${AGILE_TRIGGER_USER}
    else
        git_user_name=`git config --get remote.origin.url|cut -d@ -f1|awk -F "ssh://" '{print $2}'`
    fi
    if [ -z $git_user_name ];then
        git_user_name=`git config --get user.name`
    fi
    git clone ssh://${git_user_name}@icode.baidu.com:8235/baidu/ecom-release/feedads-prod production/
    if [ -n ${commitid} ];then
        cd production/
        git reset --hard ${commitid} > tmp.txt
        cd ../
    fi
    mv production/besas/bin/ ./production_bin
    rbnum=`cat production_bin/bin.des | awk -F"|" '{print $3}' | awk -v module_name=$MODULE_NAME -F"/" '{for(i=1;i<=NF;i++) if(match($i,module_name)) print $i}' | head -1 | awk -F"." '{print $3}'`
    rm -rf ./production_bin ./production
    echo $rbnum
}

function compile_cover
{
    echo '---------compile_cover'
    cov01 -1
    bcloud build --coverage > cover.log
    mv feedas.tar.gz ./output/
}

function get_old_online_version()
{
    oldversion=`cat env/test/production_online_version`
    echo $oldversion
}

function clear_nodiff()
{
    commitid=$1
    allflowrb=`get_allflow_rbnumber $commitid`
    [[ $allflowrb == "0" ]]&&{
        echo -e "\033[1;31m[INPUT ERROR WHEN GET ALLFLOW RBNUMBER!$allflowrb]\033[0m"
        exit 1
    }
    oldversion=`get_old_online_version`
    [[ $oldversion == "0" ]]&&{
        echo -e "\033[1;31m[GET OLD PRODUCTION ONLINE VERSION ERROR!$oldversion]\033[0m"
        return 1
    }
    for((i=$oldversion+1;i<=$allflowrb;i++))
    do
        clear_included_label $ENV_TEST_CONF_FILE "rb"$i
    done
    execshell "check_conf_data"
    echo $allflowrb > env/test/production_online_version
}
function clear_allflow()
{
    commitid=$1
    allflowrb=`get_allflow_rbnumber $commitid`
    echo "allflowrb:"$allflowrb
    [[ $allflowrb == "0" ]]&&{
        echo -e "\033[1;31m[INPUT ERROR WHEN GET ALLFLOW RBNUMBER!$allflowrb]\033[0m"
        exit 0
    }
    oldversion=`get_old_online_version`
    echo "oldversion:"$oldversion
    [[ $oldversion == "0" ]]&&{
        echo -e "\033[1;31m[GET OLD PRODUCTION ONLINE VERSION ERROR!$oldversion]\033[0m"
        return 1
    }
    ENV_TEST_FEATURE_DIFF_FILE="./env/test/feature_diff"
    for((i=$oldversion+1;i<=$allflowrb;i++))
    do
        echo "clear rb: rb"${i}
        clear_included_label $ENV_TEST_CONF_FILE "rb${i}_nodiff"
        clear_included_label $ENV_TEST_CONF_FILE "rb"$i
        clear_included_label $ENV_TEST_DATA_FILE "rb"$i
        clear_included_label $ENV_TEST_FEATURE_DIFF_FILE "rb"$i
    done
    execshell "check_conf_data"
    echo $allflowrb > env/test/production_online_version
}

function wget_quick_output
{
    source $CUR_CITOOLS/lib/common_lib.sh
    execshell "rm -rf output"
    jobid=`get_newest_success_jobid besas_trunk_quick`
    trunk_build_path=besas_trunk_quick/builds/$jobid/
    if [[ -f ../../../../trunkbuildnumber ]]
    then
        trunk_build_path=`cat ../../../../trunkbuildnumber`
    fi
    execshell "rm -f hdc"
    wget -c http://hdc.baidu-int.com:9119/home/hdc/release/hdc -O hdc 2>/dev/null
    echo 111
    echo ${quick_builds}
    echo ${trunk_build_path}
    echo $SVN_PATH
    echo 111
    execshell "chmod a+x hdc"
    execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/env ./"
    execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/output ./"
    execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/all_stubs ./"
    execshell "rm -f hdc"
    return 0
}

 #TODO:获取quick上构建的对应产出
function wget_quick_output_git
{
     source $CUR_CITOOLS/lib/common_lib.sh
     execshell "rm -rf output"
     jobid=`get_newest_success_jobid besas_trunk_quick_git`
     echo $jobid
     trunk_build_path=besas_trunk_quick_git/builds/$jobid/
     echo $trunk_build_path
     echo ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/output
     if [[ -f ../../../../trunkbuildnumber ]]
     then
	 trunk_build_path=`cat ../../../../trunkbuildnumber`
     fi
     execshell "rm -f hdc"
     wget -c http://hdc.baidu-int.com:9119/home/hdc/release/hdc -O hdc 2>/dev/null
     execshell "chmod a+x hdc"
     execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/env ./"
     execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/output ./"
     execshell "./hdc -inc-get ${quick_builds}/${trunk_build_path}/archive/$SVN_PATH/all_stubs ./"
     execshell "rm -f hdc"
     chmod a+x all_stubs/*
     chmod a+x output/bin/feedas
     return 0
}

#TODO:获取rb quick构建的产出
function wget_rb_quick_output
{
    source $CUR_CITOOLS/lib/common_lib.sh
    svn up
    execshell "rm -rf output"
    indexserver_rb_jobname=`echo $JOB_NAME | awk -F '-slow' '{print $1}'`
    echo $JOB_NAME
    echo "rb_test"
    exit 0
    indexserver_rb_jobid=`get_newest_success_jobid ${indexserver_rb_jobname}`
    rb_build_path=${indexserver_rb_jobname}/builds/${indexserver_rb_jobid}/
    execshell "rm -f hdc"
    wget -c http://hdc.baidu-int.com:9119/home/hdc/release/hdc -O hdc 2>/dev/null
    execshell "chmod a+x hdc"
    execshell "./hdc -inc-get ${quick_builds}/${rb_build_path}archive/$SVN_PATH/output/ ./"
    return 0
}

# 作用：用于统计cts+ut ccover,并编译产出
function make_publish_ut_cts()
{
    GET_TIME_BEGIN "make_publish_time"
    mkdir -p $CURPATH/output $CURPATH/cts/log $CURPATH/cts/fail_env
    [[ "x"$1 = "xcov" ]] && {
        export COVFILE=`pwd`/output/ut-$MODULE_NAME.cov
        open_cov
        #多线程需要置为1
        export COVAUTOSAVE=1
    }||{
        set_ccache_path
    }
    [[ "x"$@ != x*noclean* ]] && $MAKE clean  2>/dev/null
    [[ -n $COVFILE ]] && mkdir -p `dirname $COVFILE`
    execshell "$MAKE publish -j${SP_NUM}"
    execshell "md5sum_output"
    close_cov
    set_org_path
    GET_TIME_END "make_publish_time"
}

#作用：运行cts case 
function run_local_cts()
{
    GET_TIME_BEGIN "run_cts_time"
    mkdir -p $CURPATH/output $CURPATH/cts/log $CURPATH/cts/fail_env
    cd cts
    sh autorun.sh -a "case"
    ret=$?
    sh build.sh stop
    cd ../
    GET_TIME_END "run_cts_time"
    return $ret
}

#作用：运行cts case 并统计cts+ut的覆盖率
function run_ut_cts()
{
    GET_TIME_BEGIN "run_cts_time"
    mkdir -p $CURPATH/output $CURPATH/cts/log $CURPATH/cts/fail_env
    [[ "x"$1 = "xcov" ]] && set_ccover_path && export COVFILE=`pwd`/output/ut-$MODULE_NAME.cov
    cd cts
    sh autorun.sh "$2" "$3" "$4" "$5" "$6" "$7"
    ret=$?
    sh build.sh stop
    [[ "x"$1 = "xcov" ]] && {
        execshell "$BULLSHTML -d ../run_env/svn_diff.txt ./ccover"
        set_org_path
    }
    cd ../
    [[ "x"$@ = x*cov* ]] && covsrc 2>/dev/null
    GET_TIME_END "run_cts_time"
    return $ret
}

function single_job_usage() {
    echo -e "\033[1;33m\n常见任务的发起命令:\033[0m"
    echo -e "\033[1;33m1) 配置数据检查    : sh build.sh check_conf_data\033[0m"
    echo -e "\033[1;33m2) 云编译bin和桩   : sh build.sh publish\033[0m"
    echo -e "\033[1;33m3) 云编译UT        : sh build.sh compile_ut\033[0m"
    echo -e "\033[1;33m4) 运行全部UT      : sh build.sh run_ut\033[0m"
    echo -e "\033[1;33m5) 云编译UT并运行  : sh build.sh cluster_ut\033[0m"
    echo -e "\033[1;33m6) 运行case        : sh build.sh env_cts\033[0m"
    echo -e "\033[1;33m9) 发起BDA         : sh build.sh bda\033[0m"
    echo -e "\033[1;33m10)发起PFT         : sh build.sh pft\033[0m"
    echo -e "\033[1;33m11)发起增量覆盖率  : sh build.sh diff_cov\033[0m"
    echo -e "\033[1;32m\n更多信息请运行: sh build.sh -h\033[0m"
}
 
function admit_usage() {
    echo -e "\033[1;31mlaunch(准入测试)之前请关注:\033[0m"
    echo -e "\033[1;33m1) 只有准入测试通过，QA才会介入CR\033[0m"
    echo -e "\033[1;33m2) 只有准入测试和CR都通过，才能ci\033[0m"
    echo -e "\033[1;33m3) 准入测试包括如下内容:\033[0m"
    echo -e "\033[1;33m   * check_conf_data\033[0m"
    echo -e "\033[1;33m   * 编译bin和ut\033[0m"
    echo -e "\033[1;33m   * 执行UT和部分case\033[0m"
    echo -e "\033[1;33m   * PFT测试\033[0m"
    echo -e "\033[1;33m   * BDA测试\033[0m"
    echo -e "\033[1;33m   * 运行全部cts case\033[0m"
    echo -e "\033[1;33m4) 确保以上任务全部通过，再发起准入测试\033[0m"
    echo -e "\033[1;33m5) 发起launch: sh build.sh launch -r \"upload.py参数\""
    echo -e "\033[1;33m   * 首次launch  : sh build.sh launch -r -m \"cr message\""
    echo -e "\033[1;33m   * 更新cr      : sh build.sh launch -r -i ISSUE -m \"crsage\""
    echo -e "\033[1;33m6) 查询可用于ci的PCHECK: sh build.sh -l n(查询n个pcheck)"
    echo -e "\033[1;32m更多内容参考wiki:http://wiki.baidu.com/pages/viewpage.act?pageId=186950345"
}

function runcts_ctp()
{
    is_retry=$1
    cd cts
    if [[ -f "ctp.log" ]];then
       rm  ctp.log
    fi
    sh runCtp.sh $1| tee ctp.log
    cd ../
    sleep 3
    cts_ret=`cat cts/.cts_status_tmp`
    cd ${SCRIPT_ABS_PATH_MODULE}/cts/log
    if_failed=$(cat result.txt | grep -w "Failed")
    if [[ "$is_retry" == "retry" ]] && [[ "x$if_failed" != "x" ]];then
        run_fail_case
        cts_ret=$?
    fi
    cd ${SCRIPT_ABS_PATH_MODULE}
    [ "$cts_ret" != "0" ] && exit 1
    return $cts_ret
}

function run_fail_case()
{
    echo "Sorry!!!!!some case failed!, please check log/result.txt"
    cts_ret=`cat $SCRIPT_ABS_PATH_MODULE/cts/.cts_status_tmp`
    if [[ $cts_ret == "0" ]];then
       echo "All case pass!"
       cd ${SCRIPT_ABS_PATH_MODULE}
       exit 0
    else
        if [[ -e ${SCRIPT_ABS_PATH_MODULE}/cts/log/result.txt && $cts_ret == "255" ]];then
            cd ${SCRIPT_ABS_PATH_MODULE}/cts/log
            mv report_FT.html report_FT.html.ori
            cat result.txt |grep ".py"| grep "Failed" | awk '{$4=null ; print}' | sed 's/Failed/:/g' | sed 's/[[:space:]]//g' | sed 's/^/case\//g' > retry_case_list.txt
            mv result.txt result.txt.ori
            echo "begin to retry cts failed case on slave machine"
            cat retry_case_list.txt
            cd ${SCRIPT_ABS_PATH_MODULE}/cts
            fail_case=$(cat ./log/retry_case_list.txt)
            tmp_fail_cae=(${fail_case// /})
            fail_case_num=${#tmp_fail_cae[*]}
            if [[ $fail_case_num -lt 10 ]];then
                sh autorun.sh -a $fail_case
                retry_ret=$?
                echo "retry on slave return code is ${retry_ret}"
                cd ${SCRIPT_ABS_PATH_MODULE}/cts/log
                mv report_FT.html.ori report_FT.html
                rm -rf result.txt
                mv result.txt.ori result.txt
                if [[ -e ${SCRIPT_ABS_PATH_MODULE}/cts/fail_env ]];then
                    echo "retry run fail case, rm fail_env"
                    rm -rf ${SCRIPT_ABS_PATH_MODULE}/cts/fail_env
                fi
                cd ${SCRIPT_ABS_PATH_MODULE}
                exit ${retry_ret}
            else
                cd ${SCRIPT_ABS_PATH_MODULE}/cts/log
                mv report_FT.html.ori report_FT.html
                rm -rf result.txt
                mv result.txt.ori result.txt
                echo "fail case > 10, exit fail"
                cd ${SCRIPT_ABS_PATH_MODULE}
                exit 1
            fi
        else
            echo "${SCRIPT_ABS_PATH_MODULE}/cts/log/result.txt doesn't exit or other fail reason!!!"
            cd ${SCRIPT_ABS_PATH_MODULE}
            exit 1
        fi
    fi
}

function runcts_ctp_toos()
{
    git_archive "baidu/fengchao-qa/cts" "run_cts_on_TOOS.sh" && chmod a+x "./run_cts_on_TOOS.sh"
    sh run_cts_on_TOOS.sh $SVN_PATH 720 3600
    cts_ret=$?
    return $cts_ret
}

function upload_fail_case()
{
    if [[ -d result_log ]];then
        cd result_log || exit 1
        find ./ -name "result.txt" > temp_result_path
        while read line
        do
            cat ${line} | grep "\.py" | grep "Failed" | awk '{;print $1}' >> failed_case_list
        done < temp_result_path 
        echo "failed case list is:"
        cat failed_case_list
        cd -
    else
        cd log || exit 1
        cat result.txt | grep "\.py" | grep "Failed" | awk '{;print $1}' >> failed_case_list
        echo "failed case list is:"
        cat failed_case_list
        cd -
    fi
}

function run_case_select_xts()
{
    export git_repo_path="baidu/native-ads/besas"
    export CASE_SELECT_ONLINE=1
    module_name=`echo ${SVN_PATH} | sed 's/\//__/g'`
    if [ -n ${AGILE_BASE_REVISION} ];then
        CHANGE_MD5=`git diff ${AGILE_BASE_REVISION} ${AGILE_REVISION} | grep -a ^"[+-]" |md5sum |awk -F ' ' '{print $1}'`
    else
        CHANGE_MD5=`git diff origin/master | grep -a ^"[+-]" |md5sum |awk -F ' ' '{print $1}'`
    fi

    if [[ ! -z ${Uniq_Final_Cases_Url} && "x${Uniq_Final_Cases_Url}" != "xNULL" ]];then
        wget --no-check-certificate "${Uniq_Final_Cases_Url}" -O uniq_final_cases.txt 
    fi

    if [[ ! -e "uniq_final_cases.txt" || ! -s "uniq_final_cases.txt" ]]; then
        if [[ ! -z ${USE_LITE_CASE} && ${USE_LITE_CASE} -eq 1 ]];
        then
            #wget -q http://hdc.baidu-int.com:9119/home/afs/release/hudson/baidu/fengchao-qa/xts/sa_select_case.sh -O sa_select_case.sh
            echo "shidian:wget -q http://hdc.baidu-int.com:9119/home/nfs/release/hudson/baidu/fengchao-qa/xts/case_select_update/sa_select_case.sh -O sa_select_case.sh"
            wget -q http://hdc.baidu-int.com:9119/home/nfs/release/hudson/baidu/fengchao-qa/xts/case_select_update/sa_select_case.sh -O sa_select_case.sh
            sh sa_select_case.sh ${AGILE_MODULE_NAME} "local" ${AGILE_BASE_REVISION} ${AGILE_REVISION} "y"
        else
            cd ${SCRIPT_ABS_PATH_MODULE}/cts
            if [ -n ${AGILE_BASE_REVISION} ];then
                sh autorun_new.sh --case_select -module_name $SVN_PATH -stage local -old_commit ${AGILE_BASE_REVISION} -new_commit ${AGILE_REVISION}
            else
                sh autorun_new.sh --case_select -module_name $SVN_PATH -stage local 
            fi
            cd ${SCRIPT_ABS_PATH_MODULE}
        fi
    fi

    cd cts/
    sh build_new.sh

    sh autorun_new.sh --toos -module $SVN_PATH -timeout 3600 -case_group_time 720
    cts_ret=$?
    # 更新质量度模型数据中台表信息
    [[ ${AGILE_PIPELINE_NAME} == "changePipeline" ]] && {
        local info="{\"commit_id\":\"${AGILE_REVISION}\",\"agile_pipeline_job_build_id\":${AGILE_PIPELINE_JOB_BUILD_ID}}"
        local req="curl -H 'Content-Type:application/json' -H 'name:wangchuanwen' -H 'token:0278ce2b0be74e8abf4676647e020f75' -d '[$info]' http://qadc.baidu-int.com/api/update/xts_task_info/agile_pipeline_job_build_id"
        eval $req
    }
    if [[ -e "uniq_final_cases.txt" ]] && [[ "$CHANGE_MD5" != "" ]]; then
        afs_path="hdc-im.baidu.com:/home/afs/ecom_im/xts/xts_release/local_cts_record/${module_name}/${CHANGE_MD5}"
        [[ -f hdc ]] && rm -rf hdc
        wget -c http://hdc.baidu-int.com:9119/home/nfs/release/hdc -O hdc 2>/dev/null
        chmod a+x hdc
        ./hdc -mkdir -p CAPHI2008 $afs_path
        ./hdc -put -p CAPHI2008 uniq_final_cases.txt $afs_path
        cp uniq_final_cases.txt log/local_uniq_final_cases.txt
    fi
    cd ..
    return $cts_ret
}

function case_select_new()
{
    record_funcs "${FUNCNAME[@]}"
    #获取参数
    cd $CURPATH
    local stage='local'
    [[ ! -z $XTS_SELECT_STAGE ]] && stage=$XTS_SELECT_STAGE
    [[ "x$CASE_SELECT_ONLINE" == "x1" ]] && {
        run_hdc_retry -inc-get hdc-im.baidu.com:/home/afs/release/hudson/baidu/fengchao-qa/xts/sa_select_case.sh ./
        [[ ! -e "sa_select_case.sh" ]] && exit 1
        if [[ "x$stage" == "xtrunk" && "x"$AGILE_OLD_REVISION != "x" ]];then
            sh sa_select_case.sh ${git_repo_path} $stage $AGILE_OLD_REVISION $AGILE_REVISION
        else
            sh sa_select_case.sh ${git_repo_path} $stage $AGILE_BASE_REVISION $AGILE_REVISION
        fi
        touch $CURPATH/uniq_final_cases.txt
        to_run_case=$(cat $CURPATH/uniq_final_cases.txt)
        if [ "x${to_run_case}" == "x" ]; then
            echo_yellow "There is no case to run,skip cts"
            mkdir -p $CURPATH/cts/log
            touch $CURPATH/cts/log/report_FT.html
            touch $CURPATH/cts/log/cts.log
            echo "no case to run" > $CURPATH/cts/log/report_FT.html
            echo "no case to run" > $CURPATH/cts/log/cts.log
            cd $CURPATH
            return 1
        fi
    }
    cd $CURPATH
    return 0
}

function push_cov_data()
{
    local xdb_table='ICAFE_SPECIFY_MATCH_INFO'
    local inc_cov_report=$1
    [[ -z $AGILE_REVISION || -z $AGILE_PIPELINE_BUILD_ID ]] && return 0
    local storyid="besas-"`echo ${AGILE_COMMENTS} | awk -F "besas-" '{print $2}' | sed -r 's/^[^0-9]*([0-9]+).*/\1/'`
    [[ ! -f $inc_cov_report ]] && return 0
    while read line
    do
        echo ${line}
        [[ ${line} == "NULL%" ]] && {
            inc_cov_ratio=0
            break
        }
        line_num=`echo $line | awk '{print NF}'`
        [[ ${line_num} == 1 ]] && {
            inc_cov_ratio=`echo $line | awk '{print $1}'`
            break
        }
        branch_type=`echo $line | awk '{print $1}'`
        is_covered=`echo $line | awk '{print $2}'`
        branch_position=`echo $line | awk '{print $3}'`
        branch_name=`echo $line | awk '{print $4}'`
        letter=\"-\"
        [[ ${branch_name} == "branch" ]] && {
            letter=`echo $line | awk '{print $5}'`
            letter=`echo ${letter%:}`
        }
        [[ ${is_covered} == "nocovered" ]] && {
            covered_situation="No covered, please check!"
        } || {
            covered_situation=`echo $line | awk '{print $6}'`
        }
        one_str="{\"branch_type\":\"${branch_type}\",\"branch_position\":\"${branch_position}\",\"letter\":${letter},\"covered_situation\":\"${covered_situation}\"}"
        cov_json=$cov_json","${one_str}
    done < ${inc_cov_report}

    inc_cov_detail="["`echo ${cov_json#,}`"]"
    params="{\"CTS_INC_BRANCH_COV_str\":\"${inc_cov_ratio}\",\"CTS_INC_BRANCH_COV_DETAIL_str\":${inc_cov_detail},\"AGILE_PIPELINE_BUILD_NUMBER_lvalue\":\"${AGILE_PIPELINE_BUILD_NUMBER}\"}"
    curl -H 'Content-Type:application/json' -H 'name:chenyuqing02' -H 'token:3530286dad4e47e28de454c42b58ce4a' -d "[${params}]" http://qadc.baidu-int.com/api/updateorinsert/${xdb_table}/AGILE_PIPELINE_BUILD_NUMBER_lvalue

    return 0

}

function cts_select_after_process()
{
    module_name=`echo ${SVN_PATH} | sed 's/\//__/g'`
    if [ -n ${AGILE_BASE_REVISION} ];then
        CHANGE_MD5=`git diff ${AGILE_BASE_REVISION} ${AGILE_REVISION} | grep -a ^"[+-]" |md5sum |awk -F ' ' '{print $1}'`
    else
        CHANGE_MD5=`git diff origin/master | grep -a ^"[+-]" |md5sum |awk -F ' ' '{print $1}'`
    fi

    cd $SCRIPT_ABS_PATH_MODULE/cts
    if [[ -e "uniq_final_cases.txt" ]] && [[ "$CHANGE_MD5" != "" ]]; then
        afs_path="hdc-im.baidu.com:/home/afs/ecom_im/xts/xts_release/local_cts_record/${module_name}/${CHANGE_MD5}"
        [[ -f hdc ]] && rm -rf hdc
        wget -c http://hdc.baidu-int.com:9119/home/nfs/release/hdc -O hdc 2>/dev/null
        chmod a+x hdc
        ./hdc -mkdir -p CAPHI2008 $afs_path
        ./hdc -put -p CAPHI2008 uniq_final_cases.txt $afs_path
        cp uniq_final_cases.txt log/local_uniq_final_cases.txt
    fi
    cd $SCRIPT_ABS_PATH_MODULE
    return 0
}

function run_full_xts()
{
    cd cts/
    sh build_new.sh
    sh autorun_new.sh --toos -module $SVN_PATH -timeout 7200 -case_group_time 720 -retry_case_num 20 
    cts_ret=$?
    cd ../
    return $cts_ret
}

function run_xts()
{
    module_name=`echo ${SVN_PATH} | sed 's/\//__/g'`
    afs_path=hdc-im.baidu.com:/home/afs/ecom_im/xts/xts_release/slow_cts_record/$module_name/
    cd cts/
    sh build_new.sh

    #获取对应LOCAL cts执行的case信息
    if [ -n ${AGILE_OLD_REVISION} ];then
        CHANGE_MD5=`git diff ${AGILE_OLD_REVISION} ${AGILE_REVISION} | grep -a ^"[+-]" |md5sum |awk -F ' ' '{print $1}'`
    else
        CHANGE_MD5=""
    fi
    #拿到md5信息才会执行，说明是agile触发
    if [[ "$CHANGE_MD5" != "" ]]; then
        local body="{\"COMMIT_ID\":\"${AGILE_REVISION}\"}"
        local req="curl -H 'Content-Type:application/json' -H 'name:wangchuanwen' -H 'token:0278ce2b0be74e8abf4676647e020f75' -d '$body' http://qadc.baidu-int.com/api/scene/call/31"
        eval $req > md5_temp_ret
        local data=$(cat md5_temp_ret|python -c "import json;import sys;obj=json.load(sys.stdin);print obj['data']")
        [[ "$data" != "[]" ]] && {
            local local_commit_id=$(cat md5_temp_ret|python -c "import json;import sys;obj=json.load(sys.stdin);print obj['data'][0]['commit_id']")
            local info="{\"commit_id\":\"$local_commit_id\",\"trunk_pipeline_job_id\":${AGILE_PIPELINE_JOB_BUILD_ID}}"
            local req="curl -H 'Content-Type:application/json' -H 'name:wangchuanwen' -H 'token:0278ce2b0be74e8abf4676647e020f75' -d '[$info]' http://qadc.baidu-int.com/api/update/xts_task_info/commit_id"
            eval $req 
        }
        rm -f md5_temp_ret
        #异常情况返回FULL_CASE，上个cts成功返回SUCC，失败返回流水线号方便后续下载failed_case_list
        git_archive "baidu/nativeqa-script/nativeqa-script" "tools/my_case_select.py"
        status=$(python tools/my_case_select.py 431930 1062686 2654893)
        if [[ "$status" == "FULL_CASE" ]];then
            echo "get agile info error, run full case"
        else
            sh autorun_new.sh --case_select -module_name ${SVN_PATH} -stage trunk -old_commit $AGILE_OLD_REVISION -new_commit $AGILE_REVISION
            if [[ "$status" == "SUCC" ]];then
                echo "last trunk cts is success, so not push hdc fail case"
            else
                #将上次TRUNK cts失败case加入执行序列
                rm -f failed_case_list && wget -q  http://hdc.baidu-int.com:9119/home/afs/ecom_im/xts/xts_release/slow_cts_record/$module_name//$status/failed_case_list
                if [[ -s failed_case_list ]];then
                    echo "push last fail case to uniq_final_cases"
                    cat failed_case_list >> ../uniq_final_cases.txt
                else
                    echo "cannot get failed_case_list, run full case"
                    rm -f ../uniq_final_cases.txt
                fi
            fi
        fi
    fi

    #执行cts
    sh autorun_new.sh --toos -module $SVN_PATH -timeout 3600 -case_group_time 720
    cts_ret=$?

    #上传失败case信息，便于后面TRUNK cts执行。如果成功那么上传空文件
    if [[ ${cts_ret} != 0 ]];then
        upload_fail_case
        [[ -s failed_case_list ]] && {
            if [ -n ${AGILE_PIPELINE_BUILD_NUMBER} ];then
                rm -f hdc && wget http://hdc.baidu-int.com:9119/home/nfs/release/hdc
                chmod a+x hdc
                ./hdc -mkdir -p CAPHI2008 ${afs_path}/${AGILE_PIPELINE_BUILD_NUMBER}/
                ./hdc -put -p CAPHI2008 failed_case_list ${afs_path}/${AGILE_PIPELINE_BUILD_NUMBER}/
            fi
        }
    fi
    cd ../
    return $cts_ret
}

function run_cts_only(){
    return 0
    execshell "env_ctsonly"
    #execshell "runcts nocov -a case"
    #cts_ret=`cat cts/.cts_status_tmp`
    #[ "$cts_ret" != "0" ] && execshell "xts_send_mail `pwd` ${MODULE_NAME}" && exit 1
    execshell "runcts_ctp"
    [ "$?" != "0" ] && execshell "xts_send_mail `pwd` ${MODULE_NAME}" && exit 1
    return 0
}

function cluster_online_tools_adsrv()
{
    echo "$@"
    cxxflag=""
    [[ $@ =~ gdb  ]] && { 
        cxxflag="--cxxflags='-ggdb'"
    }    
    execshell "bcloud_build --target=publish $cxxflag"
    return 0
}

##TODO:生成proto文件对应的py文件
function gen_proto_py
{
    local proto_svn_path="https://svn.baidu.com/app/ecom/feed/trunk/interface/proto"
    svn co ${proto_svn_path} proto >/dev/null 2>&1
    [[ ! -d proto ]] && return 1
    local exact_proto_svn_path="https://svn.baidu.com/app/ecom/feed/trunk/besas/dict"
    svn co ${exact_proto_svn_path} exact_proto >/dev/null 2>&1
    [[ ! -d exact_proto ]] && return 1
    
    local protobuf_hdc_path="http://hdc.baidu-int.com:9119/home/hdc/release/protoc"
    wget -c $protobuf_hdc_path -O protoc 2>/dev/null
    chmod +x protoc
    
    ##无参数时默认生成所有相关proto的
    mkdir -p proto_py 2>/dev/null
    ./protoc --python_out ./proto_py --proto_path ./proto ./proto/*.proto
    ./protoc --python_out ./proto_py --proto_path ./exact_proto ./exact_proto/*.proto
    echo_green "生成的proto py文件如下："
    echo_green `ls ./proto_py/*`
    rm -rf proto 2>/dev/null
    rm -rf exact_proto 2>/dev/null
    rm -rf protoc 2>/dev/null
    return 0
}


function usage()
{
    cat <<HELP_END
build.sh作用:构建项目并运行相应的测试
-->本地使用
    sh build.sh                 本地local build，svn ci前必须运行
    sh build.sh local_build     本地local build，svn ci前必须运行
    sh build.sh env             使用comake2生成编译环境,同COMAKE -UBP
    sh build.sh clean           清理编译产出，但是不清理测试环境，同MAKE clean
    sh build.sh env_clean       清除已编译的文件以及unittest、cts环境
    sh build.sh make            编译产出，若存在Makefile，同make
    sh build.sh ut              编译并运行单元测试
    sh build.sh publish         清理环境，下载编译依赖，编译产出
    sh build.sh diff_comake     对比本地和最新quick的comake依赖lib版本diff
    sh build.sh codestyle diff  检查是否符合c++编码规范(带diff只检查有变更的文件)
    sh build.sh env_cts         构建cts运行环境,同cd cts;sh build.sh
    sh build.sh cts_quick       运行cts quick case,同cd cts;sh autorun.sh --ci_quick
    sh build.sh cts_slow        运行cts slow case,同cd cts;sh autorun.sh --ci_slow
    sh build.sh cts_all         运行cts all case,同cd cts;sh autorun.sh --all
    sh build.sh BDA             运行localBDA测试
    sh build.sh PFT             运行localPFT测试
    sh build.sh OPT             运行localOPT测试
    sh build.sh -h              显示help文档
-->env conf 操作
    sh build.sh check_conf_data 检查conf_diff/data_diff写法是否符合规范
-->pre-submit
    sh build.sh pre-submit
    sh build.sh pre-submit -l [n]           查看pre-submit历史的ID号,显示n条
    sh build.sh pre-submit -s [ID号]        查看pre-submit任务的状态
    sh build.sh pre-submit -p [ID号]        构建失败后重新构建,以该ID最后一次构建结果为准
    sh build.sh pre-submit -r "-i -d -m"    通过pre-submit发送CR，指定issue号、message等
    sh build.sh pre-submit -p [ID号] -r "-i -d -m"
                                            将CR绑定在指定的pre-submit ID上
    sh build.sh pre-submit -x [subpro_name] 构建指定子流程,如build,codereview
    sh build.sh pre-submit -x vitamin       运行vitamin子流程
    sh build.sh pre-submit -x confdata      运行conf配置检查子流程
    sh build.sh pre-submit -x build         运行local build子流程
    sh build.sh pre-submit -x bda           运行local bda子流程
    sh build.sh pre-submit -x pft           运行local pft子流程
-->hudson使用
    sh build.sh ci_quick        hudson用来运行check in后quick测试
    sh build.sh ci_slow         hudson用来运行check in后slow测试
HELP_END
}

function run_ut_feedas()
{
    GET_TIME_BEGIN "run_cts_time"
    mkdir -p $CURPATH/output $CURPATH/ut/log $CURPATH/ut/fail_env $CURPATH/run_env
    cp output/ut/test_feedas $CURPATH/run_env && cd $CURPATH/run_env && ./test_feedas
    ret=$?
    GET_TIME_END "run_cts_time"
    return $ret
}


case $1 in
    env_clean)
        execshell "env_clean"
    ;;
    ut)
        #execshell "bcloud_build"
        #need change BCLOUD
        execshell "run_ut_feedas"
    ;;
    ut_cov)
        COVFILE=./test.cov
        covselec_path="!framework/src/*cpp_qa_test.cpp,!strategy/src/*cpp_qa_test.cpp,!tools/src/*cpp_qa_test.cpp"
        WORKROOT=`pwd`
        get_inc_cov_info ut
    ;;
    publish)
        execshell "env_clean"
        execshell "bcloud_build"
        execshell "cp_publish_output"
    ;;
    cluster_quick)
        execshell "env_clean"
        execshell "bcloud_build"
        execshell "put_output_to_hdfs"
    ;;
    diff_bcloud)
        execshell "env_clean"
        #need change jenkins job
        execshell "diff_bcloud"
    ;;
    codestyle)
        execshell "codestyle" all
    ;;
    #need change source code add env/test/ dir
    check_conf_data)
        execshell "check_conf_data"
    ;;
    #need change add jenkins job
    wget_quick_output)
        execshell "wget_quick_output"
    ;;
    wget_quick_output_git)
        execshell "wget_quick_output_git"
    ;;
    #need change add cts case
    env_cts)
        #execshell "env_ctsonly"
        execshell "run_local_cts"
    ;;
    #need change add cts case
    cts_all)
        execshell "check_conf_data"
        #execshell "env_ctsonly"
        execshell "run_cts_only"
        execshell "runcts nocov --all"
    ;;
    launch)
        admit_usage
        read -p "ready ready?(yes|no)" order
        if [ "x"$order = "xyes" ] || [ "x"$order = "xy" ] || [ "x"$order = "xY" ]
        then
            execshell "check_svn_revision"
            [[ -n $1 && $1 != "launch" ]] && usage && exit 0
            CR_MSG=$(get_cr_message "$@")
            #need change svn hook 
            #echo "exit" && exit 0
            execshell "localbuild_process $@"
        else
            single_job_usage
        fi
        ;;
    build)
        execshell "check_svn_revision"
        execshell "env_clean"
        execshell "bcloud_build"
        #need change add ut and cts
        #execshell "run_ut"
        #execshell "env_ctsonly"
        execshell "run_cts_only"
        execshell "runcts nocov -a case/"
        #execshell "runcts nocov --canctp --autoselectservice --svn_module_name=app/ecom/feed/${MODULE_NAME} case/"
    ;;
    check_svn_revision)
        execshell "check_svn_revision"
    ;;
    check_confdata)
        execshell "check_conf_data"
    ;;
    *BDA|*bda|*PFT|*pft|OPT|opt)
        execshell "check_conf_data"
        execshell "local_agile_build feedas $@"
        execshell "write_job_record $1"
    ;;
    ci_cover)
        execshell "env_clean"
        execshell "compile_cover"
        execshell "put_output_to_hdfs" &
        wait
    ;;
    ci_quick_git)
        execshell "env_clean"
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "put_output_to_hdfs" &
        #copy_ut_data
        #execshell "run_ut"
        #wait
    ;;
    ci_quick)
        execshell "env_clean"
        #need change add jenkins job
        execshell "judge_svn_change_info"
        get_change_log_only "envorcts"
        ret_cts=$?
        get_change_log_only "unittest"
        ret_ut=$?
        if [[ $ret_cts = 1 ]]
        then 
            execshell "get_last_build_output"
            execshell "put_output_to_hdfs" &
            wait
            exit 0
        fi
        if [[ $ret_ut = 1 ]]
        then
            execshell "get_last_build_output"
            execshell "put_output_to_hdfs" &
            wait
            exit 0
        fi
        execshell "bcloud_build"
        execshell "diff_bcloud"
        execshell "put_output_to_hdfs" &
        execshell "run_ut"
        wait
    ;;
    cts_ctp)
        log_store $(date +%s)
        execshell "env_ctsonly"
        execshell "runcts_ctp"
        log_store $(date +%s)
        [[ "x$SVN_USER" != "xim-ci" ]] && {
            execshell "process_job_unsuccess_record CTP"
            execshell "write_job_record CTP"
        }
    ;;
    cts_ctp_git)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        #execshell "runcts_ctp"
        execshell "runcts_ctp_toos"
    ;;
    local_cts)
        # execshell "wget_agile_output"
        # 流水线上执行时, 在shell插件中获取产出
        execshell "cp_agile_output_to_output"
        execshell "run_case_select_xts"
    ;;
    cts_ctp_intel)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "intelligent_case_select"
        execshell "env_ctsonly"
        execshell "runcts_ctp retry"
    ;;
    local_toos_intel)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "intelligent_case_select_new"
    ;;
    cts_ctp_git_bak)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        execshell "runcts_ctp retry"
    ;;
    cts_ctp_git_no_retry)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        execshell "runcts_ctp"
    ;;
    ci_slow)
        execshell "env_clean"
        execshell "check_conf_data"
        execshell "wget_quick_output"
        execshell "env_ctsonly"
        #execshell "run_cts_only"
        execshell "runcts_ctp"
    ;;
    ci_slow_git)
	execshell "env_clean"
	execshell "check_conf_data"
	execshell "wget_quick_output_git"
	execshell "env_ctsonly"
	execshell "runcts_ctp"
        #execshell "runcts_ctp_toos"
    ;;
    trunk_toos)
	execshell "wget_quick_output_git"
	execshell "env_ctsonly"
        execshell "runcts_ctp_toos"
    ;;
    trunk_ctp_git)
        execshell "env_clean"
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        #execshell "runcts_ctp"
        execshell "runcts_ctp_toos"
    ;;
    trunk_toos_update)
        execshell "env_clean"
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        execshell "runcts_ctp_toos"
        [[ $? == 0 ]] && execshell "update_toos_time"
    ;;
    trunk_cts)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "run_xts"
    ;;
    daily_cts)
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "run_full_xts"
        [[ $? == 0 ]] && execshell "update_toos_time"
    ;;
    auto_gen_case)
        shift
        while [[ $# -gt 0 ]];
        do
            case "$1" in
                -d)
                    shift
                    dync_name=$1
                    echo "dync_name is ${dync_name}"
                    shift
                    ;;
                -n)
                    shift
                    test_name=$1
                    echo "test_name is ${test_name}"
                    shift
                    ;;
                -a)
                    shift
                    ;;
                *)
                    echo "invalid input,please check"
                    exit 1
                    ;;
            esac
        done
        [[ -z ${dync_name} || -z ${test_name} ]] && echo "invalid input,please check" && exit 1
        python auto_gen_case.py -m baidu/native-ads/besas -d ${dync_name} -n ${test_name} -a
    ;;
    trunk_ctp_git_bak)
        execshell "env_clean"
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        execshell "runcts_ctp retry"
    ;;
    cpp_check_git)
        execshell "cpp_check" 
    ;;
    clear_nodiff)
        clear_nodiff $2
    ;;
    clear_allflow)
        clear_allflow $2
    ;;
    rb_slow)
        execshell "env_clean"
        execshell "wget_rb_quick_output"
        execshell "check_conf_data"
        execshell "env_ctsonly 3"
        execshell "runcts nocov -a case/"
        #execshell "runcts nocov --canctp --autoselectservice --svn_module_name=app/ecom/feed/${MODULE_NAME} case/"
    ;;
    rb_quick)
        execshell "env_clean"
        #execshell "bcloud_build"
        execshell "wget_agile_output"
        execshell "clean_test_output"
        execshell "put_output_to_hdfs" &
        [[ $? != 0 ]] && exit 1
    ;;
    rb_cov_quick)
        execshell "env_clean"
        execshell "wget_agile_coverage_output"
        execshell "clean_test_output"
        execshell "put_output_to_hdfs" &
        [[ $? != 0 ]] && exit 1
    ;;
    publish_coverity)
        execshell "get_coverity_report"
    ;;
    cts_ctp_intel_offline)
        export CASE_SELECT_OFFLINE=1
        export COV_FILE_PATH=output/bin/feedas.cov
        export PARALLEL=3
        export NAMESPACE=feed::feedas::
        export COVTYPE=2
        export CODE_DIR=framework,strategy,tools
        execshell "wget_agile_output"
        execshell "cp_agile_output_to_output"
        execshell "env_ctsonly"
        execshell "runcts nocov -a case/"
    ;;
    cts_all_new)
        #execshell "env_clean"
        execshell "check_conf_data"
        execshell "cp_publish_output"
        execshell "env_ctsonly"
        execshell "runcts nocov -a case/"
    ;;
    ci_coverage) 
        execshell "get_ut_cts_cov --module_name=feedas -a case/"
    ;;
    coverage_new)
        git_repo_path="${SVN_PATH}"
        module_bin_name="feedas"
        namespace="feed::feedas::"
        case_code_dir="${SRC_CODE_DIR}"
        cov_code_dir="${case_code_dir}"
        module_cov_path="output/bin/feedas.cov"
        covselect_path=`echo "${SRC_CODE_DIR}" | sed "s#${SVN_PATH}/##g" | sed  "s# #/,#g"`
        #covselec_path="framework/,product/,fugue-lite/,predictor/,simulator/,strategy/,tools/,"
        cov_path_args="./output/bin/feedas.cov"
        exe_case_args="cov test.cov -a case/"
        bullshtm_args="./cts_cov_report baidu/native-ads/ feedas"
        inc_tool_args="baidu/native-ads/besas"
        local_max_retry_num=20
        # USE_AGILE_COV_COMPLIE=1 =1 使用编译插件的产出 "AGILE_COVERAGE_PRODUCT_HTTP_URL", =0 get_cts_cov_ontoos_new 内部执行本地编译
        get_cts_cov_ontoos_new "${covselect_path}&${cov_path_args}&${exe_case_args}&${bullshtm_args}&${inc_tool_args}"
        ret=$?  
        cts_select_after_process
        push_cov_data "./cts_cov_report/br_cov_result_file.txt" # &> /dev/null
        exit $ret
    ;;
    case_select_offline)
        export CASE_SELECT_OFFLINE=1
        parallel=40
        module_path="$SVN_PATH"
        bin_name="feedas"
        namespace="feed::feedas::"
        case_code_dir=`echo ${SRC_CODE_DIR} | sed "s/ /,/g"` 
        cov_code_dir="$case_code_dir"
        cov_type=2
        cov_path="output/bin/feedas.cov"
        wget_agile_coverage_output
        cd cts/
        sh build_new.sh
        sh autorun_new.sh --offline_task "$parallel" "$module_path" "$bin_name" "$namespace" "$case_code_dir" "$cov_code_dir" "$cov_type" "$cov_path"
    ;;
    trunk_cts_select)
        git_repo_path="$SVN_PATH"
        local_max_retry_num=20
        get_cts_on_toos_new
        exit $?
    ;;
    local_build|*)
        [[ -n $1 && $1 != "local_build" ]] && execshell "usage" && exit 0
        echo_green "如新增标签只是-u原有的配置项，不管是否有diff，需要增加no_diff标签，防止被query_diff中的原有的nodiff标签更新时覆盖"
        sleep 3
        execshell "check_svn_revision"
        execshell "vitamin_inc local"
        execshell "env_clean"
        execshell "check_conf_data"
        execshell "bcloud_build"
        execshell "diff_bcloud"
        execshell "run_ut"
        execshell "codestyle" diff
        execshell "env_ctsonly 3"
        execshell "runcts nocov -a case/"
        #execshell "runcts nocov --canctp --autoselectservice --svn_module_name=app/ecom/feed/${MODULE_NAME} case/"
    ;;
    publish_coverity)
        execshell "get_coverity_report"
    ;;
esac
exit 0 
