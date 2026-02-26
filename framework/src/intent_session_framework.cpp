#include <google/protobuf/reflection_ops.h>
#include <google/protobuf/message.h>
#include <google/protobuf/descriptor.h>
#include "intent_session_framework.yacl.h"
#include "intent_session_framework.h"
#include "feedas_process_data.h"

using google::protobuf::FieldDescriptor;
using google::protobuf::Reflection;

namespace feed::feedas {

template<typename T>
std::string convert_to_string(const T& value) {
    if constexpr (std::is_convertible_v<T, std::string>) {
        return value;
    }
    else {
        return std::to_string(value);
    }
}

void IntentSessionFramework::parse_value_from_reflection(const im::goldengate::intent::CommonProfile& message,
        const std::unordered_map<std::string, uint32_t>& field_name_map,
        IntentCommonProfileRes* res) {
    const Reflection* reflection = message.GetReflection();
    std::vector<const FieldDescriptor*> fields;
    reflection->ListFields(message, &fields);
    for (const FieldDescriptor* field : fields) {
        auto it = field_name_map.find(field->name());
        if (it == field_name_map.end()) {
            continue;
        }
        if (!field->is_repeated()) {
            switch (field->cpp_type()) {
#define PARSE_VALUE(TYPE, Name)                                        \
    case FieldDescriptor::CPPTYPE_##TYPE: {                            \
        if (reflection->HasField(message, field)) {                    \
            auto v = reflection->Get##Name(message, field);            \
            res->insert_field_kv(field->name(), convert_to_string(v)); \
            res->record_field_parse_succ(it->second);                  \
        }                                                              \
        break;                                                         \
    }
                PARSE_VALUE(BOOL, Bool)
                PARSE_VALUE(INT32, Int32)
                PARSE_VALUE(INT64, Int64)
                PARSE_VALUE(UINT32, UInt32)
                PARSE_VALUE(UINT64, UInt64)
                PARSE_VALUE(FLOAT, Float)
                PARSE_VALUE(DOUBLE, Double)
                PARSE_VALUE(STRING, String)
#undef PARSE_VALUE 
            }
        }
    }    
    CDEBUG_LOG("intent_common_profile_map: %s", res->print_debug_info());
}

void IntentSessionFramework::parse_intent_common_profile(const im::goldengate::intent::CommonProfile& message, 
        IntentCommonProfileRes* res) {
    if (res == nullptr) {
        CFATAL_LOG("res is nullptr");
        return;
    }
    std::unordered_map<std::string, uint32_t> field_name_map;
    ProcessData* pd = ProcessData::instance(); 
    auto& frame_conf = pd->intent_session_framework_conf;
    for (int i = 0; i < frame_conf->fields_size(); ++i) {
        auto& field_conf = frame_conf->fields(i);
        if (field_conf.has_field_name() && field_conf.is_parse() == 1) {
            field_name_map.insert({field_conf.field_name(), field_conf.field_idx()});
        }
    }
    parse_value_from_reflection(message, field_name_map, res);
}

} // namespace feed::feedas
