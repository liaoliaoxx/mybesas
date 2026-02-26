#pragma once
#include "intentservice_process_module.h"
#include "intent_service.pb.h"

namespace feed::feedas {

class IntentSessionFramework {
public:
    static void parse_value_from_reflection(const im::goldengate::intent::CommonProfile& message,
        const std::unordered_map<std::string, uint32_t>& field_name_map,
        IntentCommonProfileRes* res);
    static void parse_intent_common_profile(const im::goldengate::intent::CommonProfile& message, 
        IntentCommonProfileRes* res);    
};

} // namespace im::mixer
