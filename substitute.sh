#!/bin/bash

# 用于替换所有的adv->log_impl<T>, 避免cts报错
# 如adv->bid 会被替换为 adv->bid()

readonly WORK_DIR=$(pwd)
readonly MODE=$1

# macos:
## brew install gsed
## PATH="/opt/homebrew/opt/gnu-sed/libexec/gnubin:$PATH"
## use gsed -i

# linux
## use sed -i
readonly arch=$(arch)
if [[ $arch = "x86_64" ]]
then
    _sed=sed
elif [[ $arch = "arm64" ]]
then
    _sed=gsed
else
    _sed=sed
fi

lst=("->bid" "\.bid" "->price" "\.price" "->ad_cpm_ratio" "\.ad_cpm_ratio" "\.cvt_crowd")

function help_substitute() {
    [[ $# -ne 1 ]] && return
    local __filename=$1
    local suffix=${__filename#*.}

    # 只匹配.h / .cpp
    [[ "x$suffix" != "xh" ]] && [[ "x$suffix" != "xcpp" ]] && return

    if [[ "x$MODE" = "xtest" ]]
    then
        for sub in ${lst[@]}
        do
            $_sed -i "{ :begin;
                    /;/! {
                        $! {
                            N; b begin
                        };
                    };
                    /_LOG/ {
                        /$sub,/ {
                            s/$sub,/$sub(),/g;
                            s/CDEBUG_LOG/FEATURE_DIFF_LOG/g;
                        };
                        /$sub)/ {
                            s/$sub)/$sub())/g;
                            s/CDEBUG_LOG/FEATURE_DIFF_LOG/g;
                        };
                    };
                };" $__filename
        done
        echo "$__filename is substituted, output is $__filename.sub"
        exit
    elif [[ "x$MODE" = "xexec" ]]
    then
        for sub in ${lst[@]}
        do
            $_sed -i "{ :begin;
                    /;/! {
                        $! {
                            N; b begin
                        };
                    };
                    /_LOG\|appendf\|->set_\|\.set_/ {
                        /$sub,/ {
                            s/$sub,/$sub(),/g;
                            s/CDEBUG_LOG/FEATURE_DIFF_LOG/g;
                        };
                        /$sub)/ {
                            s/$sub)/$sub())/g;
                            s/CDEBUG_LOG/FEATURE_DIFF_LOG/g;
                        };
                    };
                };" $__filename
        done
        echo "$__filename is substituted"
        return
    else
        echo "param required"
        exit
    fi
}

function check_and_substitute() {
    [[ $# -ne 1 ]] && return

    local _work_dir=$1
    _work_dir=${_work_dir%/}

    if [[ -f $_work_dir ]]
    then
        help_substitute $_work_dir
    elif [[ -d $_work_dir ]]
    then
        for __file in $(ls -l $_work_dir | awk -F'/' '{print $NF}')
        do
            check_and_substitute $_work_dir/$__file
        done
    fi
}

check_and_substitute $WORK_DIR

# 特殊文件
if [[ "x$(basename $WORK_DIR)" = "xbesas" ]]
then
    sed -i "s/rcv_url_i_v6\.bid()/rcv_url_i_v6\.bid/g" $WORK_DIR/framework/include/feedas_adv_data.h 
    sed -i "s/rcv_url_i\.bid()/rcv_url_i\.bid/g" $WORK_DIR/framework/src/post_process_module.cpp
    sed -i "s/rcv_url_i_v6\.price()/rcv_url_i_v6\.price/g" $WORK_DIR/framework/include/feedas_adv_data.h 
    sed -i "s/rcv_url_i\.price()/rcv_url_i\.price/g" $WORK_DIR/framework/src/post_process_module.cpp
    sed -i "s/adv_data\.dca_info\.price()/adv_data\.dca_info\.price/g" $WORK_DIR/framework/src/response_process_module.cpp
    sed -i "s/dca_info\.price()/dca_info.price/g" $WORK_DIR/strategy/src/data_prepare.cpp
fi
