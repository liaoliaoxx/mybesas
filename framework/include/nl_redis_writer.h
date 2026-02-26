#pragma once

#include <cstdlib>
#include <ctime>
#include "remix_pub.h"
#include "feedas_process_data.h"
#include "feedas_adv_data.h"
#include "feedbs.pb.h"
#include "bes/nl/manager.h"
#include "bes/nl/flow_trait_ex.h"
#include "eyeserver.pb.h"

namespace feed {
namespace feedas {

class NearlineRedisWriter {
public:     
    typedef std::vector<const feed::FeedBsInfoItem*> bs_items_t;
public:     
    NearlineRedisWriter(im::remix::QueryContext* qc, adv_list_t* advlist)
                        : _qc(qc), _advlist(advlist) {}

    ~NearlineRedisWriter() {}

    std::string oaid() const;

    std::string caid() const;

    std::string imei() const;

    std::string idfa() const;

    std::string tu() const;

    std::string src_id() const;

    std::string appsid() const;

    std::string cmatch() const;

    std::string deviceid() const;

    uint32_t timeout_us() const;
    
    uint64_t sid() const;

    control_header::ovlexp_t* ovlexp_info() const;

    void clear();

    void reserve();
    
    bs_items_t& nearline_advitems(const ::bes::nearline::NLStrategyConf* nl_conf);
    bsl::mempool* xmempool() const;

    ::bes::eyeserver::EyeServerResponse* eyeserver_response(const ::bes::nearline::NLStrategyConf* nl_conf);

    void process_simplified_nearline_advitems();

    void process_nearline_advitems();

    uint32_t get_write_redis_adv_size();
    ::bes::eyeserver::EyeServerResponse* get_eyeserver_resp_from_ques(const ::bes::nearline::NLStrategyConf* nl_conf);

private:
    im::remix::QueryContext* _qc;
    adv_list_t* _advlist;
    bs_items_t _full_adv_items;
    bs_items_t _simplified_adv_items;
};

class ThreadData;

class NearlineOptions : public ::bes::nearline::Options {
public:
    const std::string& similar_pop_tag() override {
        return similar_population_tag;
    }

    int load(ThreadData& td);

private:
    std::string similar_population_tag;
};

}
}
