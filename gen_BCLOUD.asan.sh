#!/bin/sh

rm -rf BCLOUD.asan
cp BCLOUD BCLOUD.asan

# add asan cxxflags
string1=`grep '^standard_cxxflag=' BCLOUD.asan`
if [[ ${string1} != "" ]];then
    string2=${string1%\'*}
    string2=${string2}" -lasan -fPIC -fsanitize=address -fsanitize-recover=address -fno-omit-frame-pointer'"
    sed -i "s/standard_cxxflag=.*/${string2}/g" BCLOUD.asan
fi

string1=`grep '^parser_cxxflag=' BCLOUD.asan`
if [[ ${string1} != "" ]];then
    string2=${string1%\'*}
    string2=${string2}" -lasan'"
    sed -i "s/parser_cxxflag=.*/${string2}/g" BCLOUD.asan
fi

# add asan link
string1=`grep '^standard_linkflag=' BCLOUD.asan`
if [[ ${string1} != "" ]];then
    string2=${string1%\'*}
    string2=${string2}" -lasan'"
    sed -i "s/standard_linkflag=.*/${string2}/g" BCLOUD.asan
fi

string1=`grep '^LDFLAGS(' BCLOUD.asan`
if [[ ${string1} != "" ]];then
    string2=${string1%\')*}
    string2=${string2}" -lasan')"
    sed -i "s/LDFLAGS(.*/${string2}/g" BCLOUD.asan
fi

string1=`grep "^    LinkFlags('-Wl" BCLOUD.asan`
if [[ ${string1} != "" ]];then
    string2=${string1%\'),*}
    string2=${string2}" -lasan'),"
    sed -i "s/    LinkFlags('-Wl.*/${string2}/g" BCLOUD.asan
fi

# delete O2 opt
sed -i "s/-O2//g" BCLOUD.asan

# delete -W
sed -i "s/-Werror=return-type/-Wno-error/g" BCLOUD.asan

# delete third party memory management tools
sed -i '/jemalloc/d' BCLOUD.asan
