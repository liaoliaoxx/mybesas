#!/usr/bin/env python
import re
import os
import sys
import subprocess

ranker_switches_template = """\
import "yacl-options.proto";
package feed.feedas;

message FeedAsSwitchesConf {
%s

    option(yacl.yacl_conf_file) = true;
};
"""
protocmds = [
    '../../../baidu/third-party/protobuf/bin/protoc',
    '--proto_path=../../../baidu/third-party/protobuf/include', 
    '--proto_path=../../../app/ecom/im/xbuiltin/proto',
    '--proto_path=../../../baidu/im-as/yacl/proto',
    '--plugin=protoc-gen-yacl=../../../baidu/im-as/yacl/yacl_codegen.py',
    '--yacl_out',
    './yacl_proto'
]

if __name__ == '__main__':
    switch_re = re.compile("^DEFINE_switch\(\s*([A-Za-z_][A-Za-z_0-9]*)\s*\)")
    switches = set()

    tools_path = os.path.dirname(__file__)

    with open(os.path.join(tools_path, 'feedas_switches.conf')) as io:
        for line in io.read().split("\n"):
            match = switch_re.match(line)
            if match:
                switches.add(match.groups()[0])

    switches = list(switches)
    switches_path = "yacl_proto/dyn_switches.proto"
    switches_list = []
    for i in range(len(switches)):
        switches_list.append('    optional uint32 DYNC_%s = %d[default = 0];' % (switches[i], i + 1))
    switches_string = "\n".join(switches_list)
    proto_file_name = os.path.join(tools_path, switches_path)
    proto_file_path = os.path.dirname(proto_file_name)
    with open(os.path.join(proto_file_name), 'w+') as io:
        io.write(ranker_switches_template % (switches_string))
    process = subprocess.Popen(protocmds + ['-I', proto_file_path, proto_file_name])
    if process.wait() != 0:
        raise Exception("protoc failed!")
