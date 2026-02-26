#include "remix.h"
#include "string.h"
#include "stdio.h"
#include "GSTransport.h"
#include "feedas_process_data.h"
#include "flow_header/flow_header.h"

DECLARE_bool(use_baidu_rpc);

namespace feed::feedas {

extern const char *app_name();

extern const char *version_id();

extern const char *server_built();

}

namespace im::remix {

int remix_main_brpc(int argc, char** argv);

int add_gflag(char* binary_arg);

}

int main(int argc, char** argv) {
    if (argc == 2 && strcasecmp(argv[1], "-v") == 0) {
        printf("appname:\t%s\n"
               "version:\t%s\n"
               "built at:\t%s\n",
               feed::feedas::app_name(), 
               feed::feedas::version_id(), 
               feed::feedas::server_built());
        return 0;
    }
    im::gst::set_headers_injector_function(feed::feedas::inject_headers);
    
    if (argc < 2) {
        if (im::remix::add_gflag(argv[0]) < 0) {
            printf("gflags init error.\n");
            return -1;
        }
    }
    
    if (FLAGS_enable_flow_header) {
        mesh_ecom::FlowHeaderManager::set_tls_handler(feed::feedas::flow_header_tls_handler);
    }

    if (FLAGS_use_baidu_rpc) {
        return im::remix::remix_main_brpc(argc, argv);
    } else {
        return im::remix::remix_main(argc, argv);
    }
}
/* vim: set expandtab ts=4 sw=4 sts=4 tw=100: */
