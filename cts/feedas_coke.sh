#!/bin/bash

#ADD BY zhangqian24

function gen_modify_script()
{
    [[ $# -lt 3 ]] && {
        echo "参数不对."
        exit 1
    }
    conf_path=$1
    tmp_update_sh=$2
    all_output=$3
 
    echo "#!/bin/bash" > $conf_path/$tmp_update_sh
    echo "ret=0" >> $conf_path/$tmp_update_sh
    rm -f `pwd`/.cfmod.as.errmsg

    change_conf_list=("src_info.conf" "feed_src_info.conf" "src_mt_info.conf" \
        "switches.conf" "gflags.conf" "strategy_plugin" "global_params.conf")

    cat $all_output |sed '/^$/d' |while read line;
    do
        [[ -z $line ]] && continue
    
        local is_need_change=false 
        for change_conf in ${change_conf_list[@]}
        do
            echo $line | grep $change_conf -q
            if [ $? -eq 0 ]
            then
                local is_need_change=true
                break
            fi
        done

        if [ $is_need_change = true ]
        then
            gen_command $conf_path/$tmp_update_sh $line "[feedas]"
        else
            echo "'"$line"' no need execute"
        fi
    done

    echo 'exit $ret' >> $conf_path/$tmp_update_sh
}

cur_path=`pwd`

conf_path="./run_env/feedas/conf/"
conf_path_bak="./run_env/feedas/conf_cts/"
conf_path_prod="./run_env/feedas/conf_prod/"
warning_file="./run_env/feedas/log/feedas.log.wf"
prod_path="./production/prod/feedas/conf/"
cfmod_path="../../../im/production/ci_script/"
confdiff_path="../env/test/conf_diff"

if [ $# -eq 1 ] && [ $1 == "stop" ]
then
    sh build.sh stop
    exit 0
fi

if [ $# -eq 1 ] && [ $1 == "start" ]
then
    echo `sh start.sh`
    echo "start all end"
    exit 0
fi

if [ $# -eq 1 ] && [ $1 == "clean" ]
then
    sh build.sh clean
    exit 0
fi

echo "start gen feedas env...."
sh build.sh

update_conf_list=($(awk '{print $1}' update_to_prod.list)) 

#拉取production配置
if [ -d "./production/" ];then
    rm -rf ./production/
fi
wget http://hdc.baidu-int.com:9119/home/nfs/ecom_im/hudson/CI/hudson/jobs/im_trunk_production/builds/lastsuccessful/im-production.tgz
tar -xzvf im-production.tgz
cp -r $prod_path $conf_path_prod

#备份旧配置
cp -r $conf_path $conf_path_bak

#拉取production目录下的conf
for prod_conf in ${update_conf_list[@]}
do
    prod_conf_path=${prod_path}${prod_conf}
    echo `cp -f $prod_conf_path $conf_path`
done

translate_scripts="../../../im/production/ci_script/translate_scripts/"
conf_diff_path="../env/test/conf_diff"

#拉取cfmod和相关的脚本
svn co https://svn.baidu.com/app/ecom/im/trunk/production/ci_script/translate_scripts/ $translate_scripts > /dev/null

mv $translate_scripts"cfmod.as" ./
chmod +777 cfmod.as

#解析<base>标签,扩展
all_label="<base>"
all_output="all_output_$$"

gen_function=${translate_scripts}"gen_function.sh"
source $gen_function
parse_and_expand_feature $conf_diff_path "$all_label" $all_output

#根据解析后的全部命令，生成执行脚本
tmp_update_sh="tpm_commond.sh"
gen_modify_script $conf_path $tmp_update_sh $all_output

#执行脚本，只修改策略配置和开关配置文件
cd $conf_path
sh $tmp_update_sh
ret_genconf=$?
cd - >/dev/null
#清除临时文件
rm -f $conf_path/$tmp_update_sh $all_output

if [ "$ret_genconf" -eq 0 ]
then
    echo "build feedas env sucess"
fi

#启动模块
#echo `sh autorun.sh -a case/TestStart.py`
sh start.sh

if [ -f "$warning_file" ]; then
    grep -n FATAL $warning_file
fi

cp coke_filter.py ./run_env/feedas/
