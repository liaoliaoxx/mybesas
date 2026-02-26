cat simulator.log* | grep "hadoop.*-kill" | awk -F"JobClient: " '{print $2}' | sh 
