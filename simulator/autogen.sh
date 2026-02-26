#!/bin/bash
#####################################################################
#功能描述：
#1.解析CONF_DIFF,对于实验标签名下INCLUDE的每个实验组生成配置文件
#2.对于每个实验组，发起Hadoop任务
#####################################################################

#本地hadoop根目录（运行之前请更改为自己的根目录）
HADOOP_HOME=/home/hewu/hadoop/hadoop-client-taihang/hadoop/

#集群hadoop输入路径（运行之前请更改为自己的输入路径）
#INPUT_HDFS_PATH=hdfs://nmg01-taihang-hdfs.dmop.baidu.com:54310/app/dt/minos/1687/pblog/fengchao/simulation_pblog/5813/20171101/0400/0001_1_1509480000_6469.log
INPUT_HDFS_PATH=hdfs://nmg01-taihang-hdfs.dmop.baidu.com:54310/app/dt/minos/1687/pblog/fengchao/simulation_pblog/5813/20180405/*/*

#集群hadoop输出路径（运行之前请更改为自己的输出路径）
OUTPUT_HDFS_PATH=/app/ecom/fcr/hewu/output5

#Reduce任务数量
MAPPER_NUM=1000
MAP_CAPACITY=5000
REDUCER_NUM=100
REDUCE_CAPACITY=1500

#脚本路径参数
CUR_PATH=`pwd`
CONF_DIFF=$CUR_PATH/conf_diff
CONF_OUTPUT_PATH=$CUR_PATH/conf/autogen
CONF_SVN_PATH=https://svn.baidu.com/app/ecom/im/trunk/production/prod/feedas/conf/
CFMOD_SVN_PATH=https://svn.baidu.com/app/ecom/im/trunk/production/ci_script/translate_scripts/
CONF_BASE_PATH=$CUR_PATH/conf/feedas/conf
CFMOD_BIN=$CUR_PATH/conf/cfmod/cfmod.as

#最大任务并发数量控制
MAX_CONCURRENT_TASK_NUM=20
GLOBAL_EXP_NAME=''
GLOBAL_FAIL_FLAG=0

source ~/.bashrc
source ./taihang.sh

function echo_red {
    echo -e "\033[1;31m[FATAL] `date +\"%Y-%m-%d %H:%M:%S\"` $1\033[0m"
}

function echo_green {
    echo -e "\033[1;32m[NOTICE] `date +\"%Y-%m-%d %H:%M:%S\"` $1\033[0m"
}

function echo_yellow {
    echo -e "\033[1;33m[WARNNING] `date +\"%Y-%m-%d %H:%M:%S\"` $1\033[0m"
}

function autogen_usage() {
    echo "请带上实验名称标签作为参数：sh autogen.sh exper_name"
}

#输入参数、环境配置校验
[[ $# -ne 1 ]] && {
    echo_red "参数不对."
    autogen_usage
    exit 1
}
[[ ! -f $CONF_DIFF ]] && {
    echo_red "${CONF_DIFF}不存在!"
    return 1
}

#获取production的配置、cfmod的bin文件
rm -rf $CUR_PATH/conf/feedas
rm -rf $CUR_PATH/conf/autogen
#svn checkout $CONF_SVN_PATH $CUR_PATH/conf/feedas/conf/

cd $CUR_PATH/conf/
git init
git remote add origin ssh://git@icode.baidu.com:8235/baidu/ecom-release/feedads-prod
git config core.sparseCheckout true
echo feedas > .git/info/sparse-checkout
git fetch origin master --depth=2
git checkout -f FETCH_HEAD
cd -

svn checkout $CFMOD_SVN_PATH $CUR_PATH/conf/cfmod/

#更新production
cd $CONF_BASE_PATH && svn up && cd -

job_count_file=".tmp_job_count_$$"

##用法：如gen_command $output_path/$tmp_update_sh $line $platform
##作用：递归将$line 解析成可执行的命令
##参数：
##      可执行命令脚本
##      待解析的语句
function gen_command() {
    local output_sh=$1
    local line=`echo $@|awk 'BEGIN{ORS=" "}{for(i=2;i<NF;i++) print $i}' `
    local module=`echo $@|awk '{printf $NF}' `
    # 获取cfmod命令行的最后一个参数（用于-f判断）
    local last_field=`echo $line|awk '{print $NF}'`
    local confname=`echo $line|cut -d" " -f1`
    if [[ "x"$confname = "xtouch" ]]
    then
        ##直接执行命令，不通过cfmod执行
        filename=`echo $line|cut -d" " -f2`
        echo "rm -rf ${filename}" >> $output_sh
        echo "touch  ${filename}" >> $output_sh
        return 0
    fi      
    if [[ "x"$confname = "xrm" ]] 
    then
        ##直接执行命令，不通过cfmod执行
        filename=`echo $line|cut -d" " -f2`
        echo "rm -rf ${filename}" >> $output_sh
        return 0
    fi      
    if [[ "x"$confname = "xmkdir" ]] 
    then
        ##直接执行命令，不通过cfmod执行
        filename=`echo $line|cut -d" " -f2`
        echo "mkdir -p ${filename}" >> $output_sh
        return 0
    fi      

   if [[ "x"$confname = "xflags" ]] ||  [[ "x"$confname = "xgflags.conf" ]]
   then
       line=`echo $line | sed 's/\"//g'`
       local key=`echo $line|awk -F":" '{print $1}' | awk '{print $NF}'`
       local value=""
       [[ "x"`echo $line|awk -F":| " '{print $NF}'` = "xno" ]] && {
           value="no"
       }
    echo "sed -i \"/--$key$/d\" $confname" >>$output_sh
    echo "sed -i \"/--no$key$/d\" $confname" >>$output_sh
    [[ "x"`echo $line|grep -E " -u | -i "` != "x" ]] && {
        echo "echo \"--$value$key\" >>$confname" >>$output_sh
    }
    else
        local user_new_cfmod=0
        new_cfmod_module_list=("[feedas]")
        for val in ${new_cfmod_module_list[@]}
        do
            if [[ "x""$module" = "x""$val" ]]
            then
                user_new_cfmod=1
                break
            fi
        done
        #echo "user_new_cfmod:$user_new_cfmod module:$module"

        # 对于cts,将wers等模块的cfmod改成新版
        if [[ "x""$module" = "x""[cts]" ]];
        then
            # 跑cts的时候,会由conf_diff与production生成run_env的配置,从形如:
            # /home/xiangkang/wers_trunk/app/ecom/im/wers/cts/run_env/wers/conf/tmp_update_sh_27581 pc_ers_merge_exp.conf -u "chargeq_adj_delta:0" [cts]
            # 的命令串中提取出对于的模块(如wers)
            cts_module=`echo $@ | sed 's#.*/\([^/]\+\)/cts/run_env.*#\1#'`
            #echo "cts_module:$cts_module"
            new_cfmod_cts_module_list=("wers")
            for val in ${new_cfmod_cts_module_list[@]}
            do
                if [[ "x""$cts_module" = "x""$val" ]]
                then
                    user_new_cfmod=1
                    #echo "cts_module:$cts_module hit list"
                    break
                fi
            done
        fi
        #echo "user_new_cfmod:$user_new_cfmod module:$module"

        if [[ $user_new_cfmod == 1 ]]
        then
            if [[ "x"$last_field = "x-f" ]]
            then
                echo "$CFMOD_BIN -c $line 2>> `pwd`/.cfmod.as.errmsg" >> $output_sh
            else
                echo "$CFMOD_BIN -c $line" >> $output_sh
            fi
            echo 'ret=$[$ret+$?]' >> $output_sh
        else
            echo "$cfmod -c $line" >> $output_sh
            echo 'ret=$[$ret+$?]' >> $output_sh
        fi
    fi
}

##用法：如parse_feature diff_file [common] out_diff_file
##作用：从diff文件中解析出指定标签的配置命令或data_key,不展开include/INCLUDE
##参数：
##      diff_file
##      []标签 
function parse_feature() {
    [[ $# -ne 2 ]] && {
        echo_red "parse_feature参数错误$@"
        return 1
    } 
    local conf_diff=$1
    local core=`echo "$2"|sed -e 's/\[/\\\[/g' -e 's/\]/\\\]/g'`
    local start_line=`grep -n "^$core" $conf_diff|awk -F":" '{print $1}'|head -1`
    [[ -z $start_line ]] && {
        echo_red "${conf_diff}中不存在$core"
        return 1
    }
    ((start_line++))
    local end_line=$start_line
    local tmp_file=".tmp_file_$$"
    tail -n +$start_line $conf_diff > .tmp_file
    while read line_tmp
    do
        ((end_line++))
        [[ "x"`echo "$line_tmp"|grep -E "^\[|^<"` != "x" ]] && break
        ## 标签下include自身时，跳过，防止死循环
        [[ "<"`echo $line_tmp|grep -E "^INCLUDE|^include"|awk '{print $NF}'`">" == $core ]] && {
            echo_red "错误：标签$core INCLUDE自身"
            exit 1
        }
        echo $end_line >$tmp_file
    done < .tmp_file
    end_line=`cat $tmp_file 2>/dev/null`
    ((end_line--))
    rm -f $tmp_file
    [[ $end_line -ge $start_line ]] && {
        sed -n $start_line,$end_line"p" $conf_diff | grep -v "^#"
    }

    return 0
}

function close_data_prepare() {

    local tmp_update_sh=".tmp_update_sh_$$_close_data_prepare"
    local output_path="$CUR_PATH/conf/feedas/conf"

    echo "#!/bin/bash" > $output_path/$tmp_update_sh
    echo "ret=0" >> $output_path/$tmp_update_sh
    rm -f `pwd`/.cfmod.as.errmsg > /dev/null
    #cat $CUR_PATH/conf/data_prepare.diff |while read line;
    cd $CUR_PATH/conf
    rm -f $CUR_PATH/conf/data_prepare_dyn.diff
    ll ../conf/feedas/conf/ | grep strategy_plugin_gid_ | awk '{print substr($9, 21)}' | awk -F"." '{print $1}' | sort -n | xargs -n 1 sh add_gid.sh
    cd $CUR_PATH
    cat $CUR_PATH/conf/data_prepare*.diff > $CUR_PATH/conf/data_prepare.diff.tmp

    sed '/^#/d' $CUR_PATH/conf/data_prepare.diff.tmp | while read line;
    do
        [[ -z $line ]] && continue
        gen_command $output_path/$tmp_update_sh $line "[feedas]"
        #echo $output_path/$tmp_update_sh $line $platform
    done
    echo 'exit $ret' >> $output_path/$tmp_update_sh
    cd $output_path
    sh $tmp_update_sh
    ret_genconf=$?
    cd - >/dev/null
    rm -f $output_path/$tmp_update_sh
    return $ret_genconf
}

function autogen_update() {

    [[ $# -ne 2 ]] && {
        echo_red "autogen_update参数错误$@"
        exit 1
    }
    exp_conf_file=$1
    exp_name=$2

    ##根据$exp_conf_file生成可运行的命令脚本
    local tmp_update_sh=".tmp_update_sh_$$_$exp_name"
    local output_path=$CONF_OUTPUT_PATH/$exp_name

    mkdir -p $output_path
    cp -rf $CONF_BASE_PATH/* $output_path
    cp -rf $CUR_PATH/conf/simulator.conf $output_path

    echo "#!/bin/bash" > $output_path/$tmp_update_sh
    echo "ret=0" >> $output_path/$tmp_update_sh
    rm -f `pwd`/.cfmod.as.errmsg
    cat $exp_conf_file |while read line;
    do
        [[ -z $line ]] && continue
        gen_command $output_path/$tmp_update_sh $line "[feedas]"
        #echo $output_path/$tmp_update_sh $line $platform
    done
    echo 'exit $ret' >> $output_path/$tmp_update_sh
    cd $output_path
    sh $tmp_update_sh
    ret_genconf=$?
    cd - >/dev/null
    rm -f $output_path/$tmp_update_sh $exp_conf_file
    return $ret_genconf
}

function start_job() {

    [[ $# -ne 2 ]] && {
        echo_red "start_jobs参数错误$@"
        return 1
    }
    conf_base=$1
    exp_name=$2

    if [ $GLOBAL_FAIL_FLAG -eq 1 ];then
        echo "$conf_base ignore to start job for previous failure"
        exit 1
    fi

    #发起hadoop bistreaming任务
    $HADOOP_HOME/bin/hadoop bistreaming \
        -input ${INPUT_HDFS_PATH} \
        -output ${OUTPUT_HDFS_PATH}/$exp_name \
        -inputformat org.apache.hadoop.mapred.SequenceFileAsBinaryInputFormat \
        -outputformat org.apache.hadoop.mapred.TextOutputFormat \
        -mapper simulator_mapper \
        -reducer simulator_reducer \
        -file simulator_mapper \
        -file simulator_reducer \
        -file $conf_base/*.conf \
        -jobconf mapred.map.tasks=${MAPPER_NUM} \
        -jobconf mapred.job.name="hewu_simulation_job_${GLOBAL_EXP_NAME}_${exp_name}" \
        -jobconf mapred.job.queue.name="native-ad" \
        -jobconf mapred.job.priority=NORMAL \
        -jobconf mapred.max.map.failures.percent=10 \
        -jobconf mapred.job.reduce.capacity=${REDUCE_CAPACITY}\
        -jobconf mapred.job.map.capacity=${MAP_CAPACITY} \
        -jobconf stream.memory.limit=800 \
        -jobconf abaci.split.remote=true \
	    -numReduceTasks ${REDUCER_NUM}

    #判断任务是否发起成功
    [[ $? -ne 0 ]] && {
        echo_red "发起Hadoop任务失败！"
        $GLOBAL_FAIL_FLAG=1
        return 1
    }

    #任务运行完成之后，归还token
    echo >&4
    echo >&5
    echo_green "return token"

    return 0
}

function autogen_start() {

    ##找到实验标签，以[]包含的
    [[ "x"`echo $exp_name | grep -E "^\[.*\]|^<.*>"` = "x" ]] && {
        exp_name="[$exp_name]"
    }
    local exp_name_tmp=`echo "$exp_name" | sed -e 's/\[/\\\[/g' -e 's/\]/\\\]/g'`
    local start_line=`grep -n "^$exp_name_tmp" $CONF_DIFF | awk -F":" '{print $1}' | head -1`
    [[ -z $start_line ]] && {
        echo_red "${CONF_DIFF}中没有对应实验标签${exp_name}的描述."
        $GLOBAL_FAIL_FLAG=1
        return 1
    }

    ##解析其中的每个INCLUDE/include项,每项是一个实验组
    local all_exp_groups=".all_exp_groups"
    parse_feature $CONF_DIFF "$exp_name" > $all_exp_groups
    sed -i '/^#/d' $all_exp_groups

    ##创建命名管道，用于控制最大任务并发数量
    mkfifo ./fifo.$$ && exec 4<> ./fifo.$$ && rm -f ./fifo.$$
    for ((idx=0; idx<$MAX_CONCURRENT_TASK_NUM; idx++)); do
        echo >&4
        echo_green "insert token"
    done

    #监控任务的完成进度
    mkfifo ./fifo.$$ && exec 5<> ./fifo.$$ && rm -f ./fifo.$$

    #清空hdfs上的输出路径
    $HADOOP_HOME/bin/hadoop fs -test -e $OUTPUT_HDFS_PATH
    [[ $? -eq 0 ]] && {
        $HADOOP_HOME/bin/hadoop fs -rmr $OUTPUT_HDFS_PATH
        [[ $? -ne 0 ]] && {
            echo_red "清空HDFS上的输出路径失败!"
            $GLOBAL_FAIL_FLAG=1
            return 1
        }
        echo_green "清空输出路径成功"
    }
    
    ##依次解析每个实验组的内容
    exp_idx=0
    local exp_output=".exp_output_$$"
    cat $all_exp_groups | while read line;
    do
        read -u4
        echo_green "read a token"
        if [[ "x"`echo $line | grep -E "^INCLUDE|^include"` != "x" ]]
        then
            exp_group=`echo $line | awk '{print $NF}'`
            ((exp_idx++))
            echo_green "解析第$exp_idx个实验组$exp_group..."
            [[ -z $exp_group || $exp_group = "INCLUDE" || $exp_group = "include" ]] && {
                echo_red "${CONF_DIFF}格式有问题，某个INCLUDE后面无对应的实验组参数标识"
                $GLOBAL_FAIL_FLAG=1
                return 1
            }

            #解析<>标签
            parse_feature $CONF_DIFF "<$exp_group>" >> $exp_output
            [[ $? -ne 0 ]] && {
                echo_red "解析<$exp_group>标签失败"
                $GLOBAL_FAIL_FLAG=1
                return 1
            }
            sed -i '/^#/d' $exp_output
            cat $exp_output

            #叠加<>标签的内容到production
            autogen_update $exp_output $exp_group
            [[ $? -ne 0 ]] && {
                echo_red "叠加<$exp_group>标签的内容到production失败"
                $GLOBAL_FAIL_FLAG=1
                return 1
            }
            rm -f $exp_output; touch $exp_output

            ##依次发起Hadoop任务
            echo_green "发起${exp_name}实验组的Hadoop任务"
            start_job $CONF_OUTPUT_PATH/$exp_name $exp_name &
            [[ $? -ne 0 ]] && {
                echo_red "发起${exp_name}"
                $GLOBAL_FAIL_FLAG=1
                return 1
            }
        fi
    done
    #rm -f $all_exp_groups
    echo $exp_idx
    echo $exp_idx > ".tmp_job_count_$$"

    ##发起对照组的任务
#   local base_exp_name="base"
#   local output_path=$CONF_OUTPUT_PATH/$base_exp_name
#   mkdir -p $output_path
#   cp -rf $CONF_BASE_PATH/* $output_path
#   cp -rf $CUR_PATH/conf/simulator.conf $output_path
#   read -u4
#   echo_green "发起对照组的Hadoop任务"
#   start_job $CONF_OUTPUT_PATH/$base_exp_name $base_exp_name &

    return 0
}

exp_name=$1
GLOBAL_EXP_NAME=$1
log_file="simulator.log"
close_data_prepare > $log_file
autogen_start >> $log_file 2>&1

#等待hadoop任务完成
all_exp_groups=".all_exp_groups"
job_count=`cat $all_exp_groups | sed '/^$/d' | wc -l`
rm -f $all_exp_groups
echo_green "一共发起了$job_count个hadoop计算任务" >> $log_file 2>&1
echo_green "等待任务完成..." >> $log_file 2>&1
for ((idx=0; idx<$job_count; idx++)); do
    read -u5
    progress=$(( $idx + 1 ))
    echo_green "当前执行进度:$progress/$job_count" >> $log_file 2>&1
done

output_type=`cat conf/autogen/base/gflags.conf | grep simulator_output_type | awk -F"=" '{print $2}'`
if [[ $output_type -ne 4 ]]
then
    echo_green "输出类型不是4，不用自动从hdfs获取结果"
    exit
fi

#获取输出结果
sh ./get_result.sh >> $log_file 2>&1
[[ $? -ne 0 ]] && {
    echo_red "获取结果失败!" >> $log_file 2>&1
    exit 1
}
echo_green "获取结果成功!" >> $log_file 2>&1
exit 0
