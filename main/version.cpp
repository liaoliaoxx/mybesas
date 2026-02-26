namespace feed {
namespace feedas {
static const char *g_app_name = "feedas";

#ifdef __FEEDAS_VERSION_ID__
static const char *g_version_id = __FEEDAS_VERSION_ID__;
#else
static const char *g_version_id = "unknown";
#endif

#if defined(__TIMESTAMP__)
static const char *g_server_built = __TIMESTAMP__;
#else
static const char *g_server_built = "unknown";
#endif

const char *app_name() {
    return g_app_name;
}
const char *version_id() {
    return g_version_id;
}
const char *server_built() {
    return g_server_built;
}

}
}