cd run_env/feedas
./feedas >/dev/null 2>&1 &
cd xbm_pb_stub
./xbm_pb_stub -d >/dev/null 2>&1 &
cd ../feed_proxy_stub
./feed_proxy_stub >/dev/null 2>&1 &
cd ../adrest_stub
./adrest_stub >/dev/null 2>&1 &
cd ../redis_stub
./redis_stub >/dev/null 2>&1 &
cd ../redis_stub
./client_redis_stub >/dev/null 2>&1 &
cd ../new_predictor_stub
./new_predictor_stub >/dev/null 2>&1 &
cd ../meta_info_stub
./meta_info_stub >/dev/null 2>&1 &
cd ../intentservice_stub
./intentservice_stub >/dev/null 2>&1 &
cd ../rtaserver_stub
./rtaserver_stub >/dev/null 2>&1 &

