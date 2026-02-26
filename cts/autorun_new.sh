#!/bin/bash
readonly CTS_DIR=`pwd`
readonly XTS_AUTORUN_LIB="${CTS_DIR}/xts/extend/entry/xts_autorun_lib.sh"
#引用xts_auto_lib.sh代码
source ${XTS_AUTORUN_LIB}

function declare_order_param(){
    other_param_list="--adg" #声明业务线所自定义参数，如果有多个，使用逗号分割
}
function handler_other(){
    #这个函数会按照声明的顺序传入业务线声明的参数，业务线可以在这个函数里实现自己模块的特有逻辑
    #如果没有具体实现，这个函数的默认实现是调用stop_env 按照2.3中描述的stub.conf清理环境的所有进程
    if [[ "x$1" == "x--adg" ]]
    then
        echo "diy function"
    fi
    stop_env
}
main $@
