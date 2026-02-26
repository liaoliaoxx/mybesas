#!/bin/sh

KIRIN_TOOL_ID=213407

EXPECTED_GEN_FILES=(
"env/test/besas_conf_diff"
"env/test/besas_data_diff"
)

function main()
{
    if [[ ! -d env/test ]]; then
        echo "env/test: not found. PWD:$PWD"
        return 1
    fi
    if [[ ! -f gen_diff_file.py ]]; then
        echo "gen_diff_file.py: not found. PWD:$PWD"
        return 1
    fi

    local repo=$1
    local commit_id=$2
    local branch=$3

    # request API
    local res_file=`mktemp -p . `
    local kirin_task_id=0
    local retry_num=5
    while [[ $retry_num -gt 0 ]]; do
        if [[ ${kirin_task_id} -eq 0 ]]; then
            curl -s http://kirin.baidu-int.com/api/tool/${KIRIN_TOOL_ID} -H 'Content-Type: application/json' -d '{
"parameter": "{\"repo\":\"'${repo}'\",\"commit_id\":\"'${commit_id}'\",\"branch\":\"'${branch}'\"}",
"name": "duanyifei",
"token": "9cbdc6b40e50442ea353364e6588e9f9",
"callback": ""
}' -o $res_file
        else
            curl -s http://kirin.baidu-int.com/api/task/${kirin_task_id} -H 'Content-Type: application/json' -o $res_file
        fi
        if [[ $? -eq 0 ]]; then
            rm -rf env/test/_task_id.txt env/test/conf_* env/test/*_conf_diff env/test/data_* env/test/*_data_diff
            # generate
            python gen_diff_file.py $res_file

            # extract kirin task id
            kirin_task_id=0
            if [[ -s env/test/_task_id.txt ]]; then
                kirin_task_id=`head -1 env/test/_task_id.txt `
            fi

            # check generated files
            local check_passed=1
            for gen_file in "${EXPECTED_GEN_FILES[@]}"; do
                if [[ ! -f $gen_file ]]; then
                    echo "$gen_file: not generated."
                    check_passed=0
                    break
                fi
            done
            if [[ ${check_passed} -eq 1 ]]; then
                break
            fi
        fi

        retry_num=$((retry_num - 1))
        sleep 3
    done
    rm -rf $res_file env/test/_task_id.txt

    if [[ $retry_num -eq 0 ]]; then
        echo "request kirin API failed."
        return 1
    fi

    # post-process
    # touch env/test/conf_feature
    # touch env/test/data_feature
    if [[ -f env/test/qa.diff ]]; then
        cat env/test/qa.diff >> env/test/besas_conf_diff
    fi
    cp env/test/besas_conf_diff env/test/conf_diff
    cp env/test/besas_data_diff env/test/data_diff

    return 0
}

# ChangePipeline : sh -x gen_conf_data_diff.sh ${AGILE_MODULE_NAME} ${AGILE_BASE_REVISION} ${AGILE_COMPILE_BRANCH_REF}
# others         : sh -x gen_conf_data_diff.sh ${AGILE_MODULE_NAME} ${AGILE_REVISION} ${AGILE_COMPILE_BRANCH}
main $@
