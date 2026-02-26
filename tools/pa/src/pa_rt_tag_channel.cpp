#include "pa_rt_tag_channel.h"

namespace feed {
namespace feedas {

char PA_RT_TAG_CPM_DICT[] = "pa_rt_tag_cpm_dict";
bool SeekXbuiltinHelper::seek_rt_tag_cpm(
        uint32_t version, uint64_t fea_id, feed::feedas::dict::RtTagCpmDict& tag_item) {
    return Dict::seek<PA_RT_TAG_CPM_DICT>(version, fea_id, &tag_item) 
        == xbuiltin::RESULT_FOUND; 
}

char PA_RT_TAG_CMATCH_CPM_DICT[] = "pa_rt_tag_cmatch_cpm_dict";
bool SeekXbuiltinHelper::seek_rt_tag_cmatch_cpm(
        uint32_t version, uint64_t fea_id, uint32_t cmatch_id, 
        feed::feedas::dict::RtTagCmatchCpmDict& tag_item) {
    return Dict::seek<PA_RT_TAG_CMATCH_CPM_DICT>(version, fea_id, cmatch_id, &tag_item) 
        == xbuiltin::RESULT_FOUND; 
}


char PA_DMPID_TO_IT[] = "pa_dmpid_to_it";
bool SeekXbuiltinHelper::seek_dmpid_to_it(uint64_t rt_fea_id,
        feed::feedas::dict::DmpidToIt& dmpid_to_it) {
    return xbuiltin::RESULT_FOUND == 
        Dict::seek<PA_DMPID_TO_IT>(rt_fea_id, &dmpid_to_it);
}
   
char PA_DMPID_TO_ERIS_IT[] = "pa_dmpid_to_eris_it";
bool SeekXbuiltinHelper::seek_dmpid_to_eris_it(uint64_t rt_fea_id, 
        feed::feedas::dict::DmpidToErisIt& dmpid_to_eris_it) {
    return xbuiltin::RESULT_FOUND == 
        Dict::seek<PA_DMPID_TO_ERIS_IT>(rt_fea_id, &dmpid_to_eris_it);
}

extern char PA_DMPID_MAP[]; 
bool SeekXbuiltinHelper::seek_dmpid_map(uint64_t tag_id,
        feed::feedas::dict::DmpidMapDict& dmpid_map) {
    return Dict::seek<PA_DMPID_MAP>(
            tag_id, &dmpid_map) == xbuiltin::RESULT_FOUND;
}

} // namespace feedas
} // namespace feed
