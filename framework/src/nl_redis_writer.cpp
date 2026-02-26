#include "nl_redis_writer.h"
#include "data_manager_module.h"
#include "feedas_thread_data.h"
#include "feedproxy_process_module.h"
#include "bes/nl/handler.h"
#include "bes/nl/nearline_storage.pb.h"

DECLARE_bool(qa_cts_test);

namespace feed {
namespace feedas {

std::string NearlineRedisWriter::oaid() const {
    return TD(_qc).aspreq_data.oaid;
}

std::string NearlineRedisWriter::caid() const {
    return "_";
}

std::string NearlineRedisWriter::imei() const {
    return TD(_qc).aspreq_data.imei;
}

std::string NearlineRedisWriter::idfa() const {
    return TD(_qc).aspreq_data.idfa;
}

std::string NearlineRedisWriter::tu() const {
    CDEBUG_LOG("NearlineRedisWriter::tu:[%s]", TD(_qc).aspreq_data.chargelog[0].tu);
    return TD(_qc).aspreq_data.chargelog[0].tu;
}

std::string NearlineRedisWriter::src_id() const {
    return std::to_string(TD(_qc).aspreq_data.src_id[0]);
}

std::string NearlineRedisWriter::appsid() const {
    CDEBUG_LOG("NearlineRedisWriter::appsid:[%s]", TD(_qc).aspreq_data.chargelog[0].app_sid);
    return TD(_qc).aspreq_data.chargelog[0].app_sid;
}

std::string NearlineRedisWriter::cmatch() const {
    CDEBUG_LOG("NearlineRedisWriter::cmatch:[%s]", std::to_string(TD(_qc).aspreq_data.cmatch[0]));
    return std::to_string(TD(_qc).aspreq_data.cmatch[0]);
}

std::string NearlineRedisWriter::deviceid() const {
    CDEBUG_LOG("NearlineRedisWriter::deviceid:[%s]", TD(_qc).aspreq_data.device_id);
    return TD(_qc).aspreq_data.device_id;
}

uint32_t NearlineRedisWriter::timeout_us() const {
    return 0; 
}

uint64_t NearlineRedisWriter::sid() const {
    auto& _td = TD(_qc);
    CDEBUG_LOG("NearlineRedisWriter::sid:[%llu]", _td.aspreq_data.qid_64);
    return _td.aspreq_data.qid_64;
}

control_header::ovlexp_t* NearlineRedisWriter::ovlexp_info() const {
    CDEBUG_LOG("NearlineRedisWriter::ovlexp_info:[%p]", TD(_qc).ovlexp_info);
    return TD(_qc).ovlexp_info;
}

void NearlineRedisWriter::clear() {
    auto& _td = TD(_qc);
    _full_adv_items.clear();
    if (!FLAGS_enable_pb3_arena) {
        for(auto idx = 0; idx < _simplified_adv_items.size(); ++idx) {
            delete _simplified_adv_items[idx];
        }
    }
    _simplified_adv_items.clear();
}

void NearlineRedisWriter::reserve() {
    auto& _td = TD(_qc);
    auto size = _advlist->size();
    _full_adv_items.reserve(size);
    _simplified_adv_items.reserve(size);
    auto* arena = bes::proxy::get_arena(_td.besproxy_nanosvr_qctx.context());
    for(auto idx = 0; idx < size; ++idx) {
        _simplified_adv_items.emplace_back(FLAGS_enable_pb3_arena ? 
            ::google::protobuf::Arena::CreateMessage<feed::FeedBsInfoItem>(arena) :
            new feed::FeedBsInfoItem());
    }
}

uint32_t NearlineRedisWriter::get_write_redis_adv_size() {
    return _full_adv_items.size();
}

void NearlineRedisWriter::process_nearline_advitems() {
    auto& _td = TD(_qc);

    _advlist->sort([](const advt_data_t* lh, const advt_data_t* rh) {
            return lh->multarget_pricesort_score > rh->multarget_pricesort_score;
    });

    auto* bs_adv_resp = bes::proxy::get_bs_adv_resp(_td.besproxy_nanosvr_qctx.context());
    for (auto iter = _advlist->begin(); iter != _advlist->end(); ++iter) {
        auto iter_adv = bs_adv_resp->find(g_switches_on(nl_key_based_on_unit_id) ?
                                         (*iter)->unit_id : (*iter)->com_idea_id);
        if (iter_adv != bs_adv_resp->end()) {
            _full_adv_items.emplace_back(iter_adv->second);
        } else { // should be found;
            CWARNING_LOG("unit_id/com_idea_id:[%u] is NOT found in bs_adv_resp",
                         g_switches_on(nl_key_based_on_unit_id) ? (*iter)->unit_id : (*iter)->com_idea_id);
        }
    }

    process_simplified_nearline_advitems();

    CDEBUG_LOG("_full_adv_items.size():[%u], _simplified_adv_items.size():[%u]", _full_adv_items.size(), _simplified_adv_items.size());
}

void NearlineRedisWriter::process_simplified_nearline_advitems() {
    auto& _td = TD(_qc);
    //这样写在全流量平台上做流量压缩，虽然有一定的cpu增加，但是是后置的，且初期是小流量，性能风险还好；前期工期原因，后面再在全流量场景下改成挨个只填必要字段
    for(auto idx = 0; idx < _full_adv_items.size(); ++idx) {
        auto* ptr = const_cast<feed::FeedBsInfoItem*>(_simplified_adv_items[idx]);
        if (ptr) {
            ptr->CopyFrom(*_full_adv_items[idx]);
            ptr->clear_di_info();
            ptr->clear_general_trans_info();
        }
    }
}

bsl::mempool* NearlineRedisWriter::xmempool() const {
    // return _qc->get_mem_pool();
    return im::GlobalMempool::instance();
}

::bes::eyeserver::EyeServerResponse* NearlineRedisWriter::eyeserver_response(const ::bes::nearline::NLStrategyConf* nl_conf) {
    auto& _td = TD(_qc);
    if (nl_conf->stra_type() == bes::nearline::StraType::STRA_EYESERVER) {
        return (void*)(get_eyeserver_resp_from_ques(nl_conf));
    }
    return nullptr;       
}

NearlineRedisWriter::bs_items_t& NearlineRedisWriter::nearline_advitems(
                                const ::bes::nearline::NLStrategyConf* nl_conf) {
    auto& _td = TD(_qc);
    if (!nl_conf) return _full_adv_items;

    if (bes::nearline::StraType::NEARLINE_ADV_DATA_FULL == nl_conf->stra_type()) {
        return _full_adv_items;
    } else if(bes::nearline::StraType::NEARLINE_ADV_DATA == nl_conf->stra_type()) {
        return _simplified_adv_items;
    } else if (bes::nearline::StraType::NEARLINE_FLOW_COMPRESSION == nl_conf->stra_type()) {
        return _simplified_adv_items;
    }
    return _full_adv_items;
}

int NearlineOptions::load(ThreadData& td) {
    feedas_feed::asp_req_t* asp_req_idl = td.asp_req_idl;
    if (!asp_req_idl) {
        return -1;
    }
    feedas_feed::_asp_req_from_ui_t* asp_ui_req = asp_req_idl->m_from_upper_ui();
    if (!asp_ui_req) {
        return -1;
    }
    int sz = asp_ui_req->user_q_vec_size();
    for (int i = 0; i < sz; ++i) {
        if (asp_ui_req->user_q_vec(i).has_similar_population_tag()) {
            similar_population_tag = asp_ui_req->user_q_vec(i).similar_population_tag();
            return 0;
        }
    }
    return -1;
}

::bes::eyeserver::EyeServerResponse* NearlineRedisWriter::get_eyeserver_resp_from_ques(const ::bes::nearline::NLStrategyConf* nl_conf) {
    auto &_td = TD(_qc);
    auto& eyeserver_resp_ques = _td.eyeserver_resp_ques;
    if (nl_conf != nullptr) {
        std::string stra_name = nl_conf->stra_name();
        if (stra_name != "" && eyeserver_resp_ques.find(stra_name) != eyeserver_resp_ques.end()) {
            CDEBUG_LOG("get stra adv succ, stra_name:%s", stra_name.c_str());
            if (eyeserver_resp_ques[stra_name] == nullptr) {
                CFATAL_LOG("eyeserver_resp_ques ptr is null, for stra_name:%s", stra_name.c_str());
            } else {
                return eyeserver_resp_ques[stra_name];
            }
        } else {
            CFATAL_LOG("not have advs for stra_name:%s", stra_name.c_str());
        }
    }
    return _td.default_eyeserver_resp;
}

}
}
