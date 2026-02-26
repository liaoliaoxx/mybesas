#!/bin/bash
function get_pid
{
    local prog=$1
    local user=$2
    local prog_path=$3
    local ret=2
    local trash_path="/home/$(echo "`whoami`" | awk '{print $1}')/.__trash/"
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

function kill_prog()
{
    name=$1
    username=$2
    prog_path=$3
    pids=`get_pid $name $username $prog_path`
    echo $pids>/dev/null
    if [ $? -eq 0 ] ;then
        for pid in $pids
        do
            echo "$name,$pid"
            kill -9 $pid
        done
    fi
}

set_conf_param()
{
	filename="$1"
	param="$2"
	value="$3"
	sed -i "s#$2[ \t]*=.*#$2 = $3#" $1
}

cfont()
{
    while (($#!=0))
    do
        case $1 in
            -b)
                echo -ne " ";
                ;;
            -t)
                echo -ne "\t";
                ;;
            -n)
                echo -ne "\n";
                ;;
            -black)
                echo -ne "\033[30m";
                ;;
            -red)
                echo -ne "\033[31m";
                echo -ne "\033[1m";
                ;;
            -green)
                echo -ne "\033[32m";
                echo -ne "\033[1m";
                ;;
            -yellow)
                echo -ne "\033[33m";
                ;;
            -blue)
                echo -ne "\033[34m";
                echo -ne "\033[1m";
                ;;
            -purple)
                echo -ne "\033[35m";
                ;;
            -cyan)
                echo -ne "\033[36m";
                echo -ne "\033[1m";
                ;;
            -white|-gray)
                echo -ne "\033[37m";
                ;;
            -reset)
                echo -ne "\033[0m";
                ;;
            -h|-help|--help)
                echo "Usage: cfont -color1 message1 -color2 message2 ...";
                echo "eg:       cfont -red [ -blue message1 message2 -red ]";
                ;;
            *)
                echo -ne "$1"
                ;;
        esac
        shift
    done
}

