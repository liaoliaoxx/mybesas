gid=$1
cat close_data_prepare.conf_diff.tpl | sed "s/@@/$1/g" >> data_prepare_dyn.diff
