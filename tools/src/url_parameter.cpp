#include "url_parameter.h"

namespace feed {
namespace feedas {

//
const std::string Constants::UNDEFINED_STRING_VAL_REQUIRED = "__UNDEFINED_STRING_VAL_REQUIRED__";

const std::string Constants::DEFAULT_STRING_VAL = "";

// BaiduBase64
static const std::string baidu_base64_chars = "0KajD7AZcF2QnPr5fwiHRNygmupUTIXx69BWb-hMCGJo_V8Eskz1YdvL34letqSO";
std::string BaiduBase64::encode(const unsigned char *input_bytes, unsigned int input_bytes_len) {
    std::string ret;
    int iter = 0;
    uint8_t char_array_3[3];
    uint8_t char_array_4[4];

    while (input_bytes_len--) {
        char_array_3[iter++] = *(input_bytes++);
        if (iter == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;
            for (iter = 0; iter < 4; iter += 1) {
                ret += baidu_base64_chars[char_array_4[iter]];
            }
            iter = 0;
        }
    }

    int last_iter = iter;
    if (last_iter > 0) {
        for (; iter < 3; iter += 1) {
            char_array_3[iter] = '\0';
        }
        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] = char_array_3[2] & 0x3f;
        for (iter = 0; iter < 4 && iter < last_iter + 1; iter += 1) {
            ret += baidu_base64_chars[char_array_4[iter]];
        }
    }

    return ret;
}

std::string BaiduBase64::encode(const std::vector<unsigned char> &input_bytes) {
    return input_bytes.empty() ?
        "" :
        BaiduBase64::encode(&input_bytes[0], input_bytes.size());
}

std::vector<unsigned char> BaiduBase64::decode(const std::string&) {
    std::vector<unsigned char> ret;
    // TODO
    return ret;
}

// ClickType
uint16_t ClickType::to_opt_from(uint32_t click_type) {
    switch (click_type) {
    case ClickType::FC:
        return OptFrom::FC;
    case ClickType::FEED_CPC:
        return OptFrom::FEED_CPC;
    default:
        return OptFrom::OTHER_OPT_FROM;
    }
    return OptFrom::OTHER_OPT_FROM;
}

uint32_t ClickType::from_opt_from(uint16_t opt_from) {
    switch (opt_from) {
    case OptFrom::FC:
        return ClickType::FC;
    case OptFrom::FEED_CPC:
        return ClickType::FEED_CPC;
    default:
        return ClickType::OTHER_CLICK_TYPE;
    }
    return ClickType::OTHER_CLICK_TYPE;
}

// Crc

// See also: https://console.cloud.baidu-int.com/devops/icode/repos/baidu/im-as/common-nodes/blob/master:rcvurl/url_utility.cpp#L8

uint32_t CRC::_s_crc_32_tab[] = {
    0x00000000L, 0x77073096L, 0xee0e612cL, 0x990951baL, 0x076dc419L,
    0x706af48fL, 0xe963a535L, 0x9e6495a3L, 0x0edb8832L, 0x79dcb8a4L,
    0xe0d5e91eL, 0x97d2d988L, 0x09b64c2bL, 0x7eb17cbdL, 0xe7b82d07L,
    0x90bf1d91L, 0x1db71064L, 0x6ab020f2L, 0xf3b97148L, 0x84be41deL,
    0x1adad47dL, 0x6ddde4ebL, 0xf4d4b551L, 0x83d385c7L, 0x136c9856L,
    0x646ba8c0L, 0xfd62f97aL, 0x8a65c9ecL, 0x14015c4fL, 0x63066cd9L,
    0xfa0f3d63L, 0x8d080df5L, 0x3b6e20c8L, 0x4c69105eL, 0xd56041e4L,
    0xa2677172L, 0x3c03e4d1L, 0x4b04d447L, 0xd20d85fdL, 0xa50ab56bL,
    0x35b5a8faL, 0x42b2986cL, 0xdbbbc9d6L, 0xacbcf940L, 0x32d86ce3L,
    0x45df5c75L, 0xdcd60dcfL, 0xabd13d59L, 0x26d930acL, 0x51de003aL,
    0xc8d75180L, 0xbfd06116L, 0x21b4f4b5L, 0x56b3c423L, 0xcfba9599L,
    0xb8bda50fL, 0x2802b89eL, 0x5f058808L, 0xc60cd9b2L, 0xb10be924L,
    0x2f6f7c87L, 0x58684c11L, 0xc1611dabL, 0xb6662d3dL, 0x76dc4190L,
    0x01db7106L, 0x98d220bcL, 0xefd5102aL, 0x71b18589L, 0x06b6b51fL,
    0x9fbfe4a5L, 0xe8b8d433L, 0x7807c9a2L, 0x0f00f934L, 0x9609a88eL,
    0xe10e9818L, 0x7f6a0dbbL, 0x086d3d2dL, 0x91646c97L, 0xe6635c01L,
    0x6b6b51f4L, 0x1c6c6162L, 0x856530d8L, 0xf262004eL, 0x6c0695edL,
    0x1b01a57bL, 0x8208f4c1L, 0xf50fc457L, 0x65b0d9c6L, 0x12b7e950L,
    0x8bbeb8eaL, 0xfcb9887cL, 0x62dd1ddfL, 0x15da2d49L, 0x8cd37cf3L,
    0xfbd44c65L, 0x4db26158L, 0x3ab551ceL, 0xa3bc0074L, 0xd4bb30e2L,
    0x4adfa541L, 0x3dd895d7L, 0xa4d1c46dL, 0xd3d6f4fbL, 0x4369e96aL,
    0x346ed9fcL, 0xad678846L, 0xda60b8d0L, 0x44042d73L, 0x33031de5L,
    0xaa0a4c5fL, 0xdd0d7cc9L, 0x5005713cL, 0x270241aaL, 0xbe0b1010L,
    0xc90c2086L, 0x5768b525L, 0x206f85b3L, 0xb966d409L, 0xce61e49fL,
    0x5edef90eL, 0x29d9c998L, 0xb0d09822L, 0xc7d7a8b4L, 0x59b33d17L,
    0x2eb40d81L, 0xb7bd5c3bL, 0xc0ba6cadL, 0xedb88320L, 0x9abfb3b6L,
    0x03b6e20cL, 0x74b1d29aL, 0xead54739L, 0x9dd277afL, 0x04db2615L,
    0x73dc1683L, 0xe3630b12L, 0x94643b84L, 0x0d6d6a3eL, 0x7a6a5aa8L,
    0xe40ecf0bL, 0x9309ff9dL, 0x0a00ae27L, 0x7d079eb1L, 0xf00f9344L,
    0x8708a3d2L, 0x1e01f268L, 0x6906c2feL, 0xf762575dL, 0x806567cbL,
    0x196c3671L, 0x6e6b06e7L, 0xfed41b76L, 0x89d32be0L, 0x10da7a5aL,
    0x67dd4accL, 0xf9b9df6fL, 0x8ebeeff9L, 0x17b7be43L, 0x60b08ed5L,
    0xd6d6a3e8L, 0xa1d1937eL, 0x38d8c2c4L, 0x4fdff252L, 0xd1bb67f1L,
    0xa6bc5767L, 0x3fb506ddL, 0x48b2364bL, 0xd80d2bdaL, 0xaf0a1b4cL,
    0x36034af6L, 0x41047a60L, 0xdf60efc3L, 0xa867df55L, 0x316e8eefL,
    0x4669be79L, 0xcb61b38cL, 0xbc66831aL, 0x256fd2a0L, 0x5268e236L,
    0xcc0c7795L, 0xbb0b4703L, 0x220216b9L, 0x5505262fL, 0xc5ba3bbeL,
    0xb2bd0b28L, 0x2bb45a92L, 0x5cb36a04L, 0xc2d7ffa7L, 0xb5d0cf31L,
    0x2cd99e8bL, 0x5bdeae1dL, 0x9b64c2b0L, 0xec63f226L, 0x756aa39cL,
    0x026d930aL, 0x9c0906a9L, 0xeb0e363fL, 0x72076785L, 0x05005713L,
    0x95bf4a82L, 0xe2b87a14L, 0x7bb12baeL, 0x0cb61b38L, 0x92d28e9bL,
    0xe5d5be0dL, 0x7cdcefb7L, 0x0bdbdf21L, 0x86d3d2d4L, 0xf1d4e242L,
    0x68ddb3f8L, 0x1fda836eL, 0x81be16cdL, 0xf6b9265bL, 0x6fb077e1L,
    0x18b74777L, 0x88085ae6L, 0xff0f6a70L, 0x66063bcaL, 0x11010b5cL,
    0x8f659effL, 0xf862ae69L, 0x616bffd3L, 0x166ccf45L, 0xa00ae278L,
    0xd70dd2eeL, 0x4e048354L, 0x3903b3c2L, 0xa7672661L, 0xd06016f7L,
    0x4969474dL, 0x3e6e77dbL, 0xaed16a4aL, 0xd9d65adcL, 0x40df0b66L,
    0x37d83bf0L, 0xa9bcae53L, 0xdebb9ec5L, 0x47b2cf7fL, 0x30b5ffe9L,
    0xbdbdf21cL, 0xcabac28aL, 0x53b39330L, 0x24b4a3a6L, 0xbad03605L,
    0xcdd70693L, 0x54de5729L, 0x23d967bfL, 0xb3667a2eL, 0xc4614ab8L,
    0x5d681b02L, 0x2a6f2b94L, 0xb40bbe37L, 0xc30c8ea1L, 0x5a05df1bL,
    0x2d02ef8dL
};

uint32_t CRC::calc_crc32(const unsigned char *input_bytes, unsigned int input_bytes_len) {
    uint32_t c = 0;
    uint32_t crc = (uint32_t) 0xffffffffUL;

    if (nullptr == input_bytes) {
        c = 0xffffffffUL;
    } else {
        c = crc;
        if (input_bytes_len > 0) {
            do {
                c = _s_crc_32_tab[((int) c ^ (*input_bytes++)) & 0xff] ^ (c >> 8);
            } while ((--input_bytes_len) > 0);
        }
    }
    crc = c;

    return c ^ 0xffffffffUL;
}

uint32_t CRC::calc_crc32(const std::vector<unsigned char> &input_bytes) {
    return input_bytes.empty() ?
        0 :
        CRC::calc_crc32(&input_bytes[0], input_bytes.size());
}

// BinaryPackUnpack
void BinaryPackUnpack::pack_uint8(std::vector<unsigned char> &byte_buffer, uint8_t value) {
    byte_buffer.push_back((unsigned char) value);
}

void BinaryPackUnpack::pack_uint16(std::vector<unsigned char> &byte_buffer, uint16_t value) {
    byte_buffer.push_back((unsigned char) (value & 0x00ff));
    byte_buffer.push_back((unsigned char) ((value & 0xff00) >> 8));
}

void BinaryPackUnpack::pack_uint32(std::vector<unsigned char> &byte_buffer, uint32_t value) {
    byte_buffer.push_back((unsigned char) (value & 0x000000ff));
    byte_buffer.push_back((unsigned char) ((value & 0x0000ff00) >> 8));
    byte_buffer.push_back((unsigned char) ((value & 0x00ff0000) >> 16));
    byte_buffer.push_back((unsigned char) ((value & 0xff000000) >> 24));
}

void BinaryPackUnpack::pack_uint64(std::vector<unsigned char> &byte_buffer, uint64_t value) {
    byte_buffer.push_back((unsigned char) (value & 0x00000000000000ff));
    byte_buffer.push_back((unsigned char) ((value & 0x000000000000ff00) >> 8));
    byte_buffer.push_back((unsigned char) ((value & 0x0000000000ff0000) >> 16));
    byte_buffer.push_back((unsigned char) ((value & 0x00000000ff000000) >> 24));
    byte_buffer.push_back((unsigned char) ((value & 0x000000ff00000000) >> 32));
    byte_buffer.push_back((unsigned char) ((value & 0x0000ff0000000000) >> 40));
    byte_buffer.push_back((unsigned char) ((value & 0x00ff000000000000) >> 48));
    byte_buffer.push_back((unsigned char) ((value & 0xff00000000000000) >> 56));
}

void BinaryPackUnpack::pack_std_string(std::vector<unsigned char> &byte_buffer, const std::string & value) {
    for (const char & c : value) {
        byte_buffer.push_back((unsigned char) c);
    }
}
void BinaryPackUnpack::pack_1_byte_var_length_std_string(std::vector<unsigned char> &byte_buffer,
    const std::string & value) {
    byte_buffer.push_back((unsigned char) value.length());
    for (const char & c : value) {
        byte_buffer.push_back((unsigned char) c);
    }
}

// BDVID
BdVid BdVid::decode(const std::string&) {
    BdVid res;
    // TODO
    return res;
}

std::string BdVid::encode() const {
    CHECK_STAT(BdVid::VERSION_2 == this->_version, "", "Malformed bd_vid, unsupported version = %" PRIu8 ".",
        this->_version);
    CHECK_STAT(!(BdVid::STYLE_A != this->_style && BdVid::STYLE_B != this->_style), "", 
        "Malformed bd_vid, unsupported style = %" PRIu8 ".",
        this->_style);
    std::string res = "";
    if (BdVid::STYLE_A == this->_style) {
        // 形式A：仅 logid，不做 baiduBase64 编码
        res = StringUtils::printf_to_string("%" PRIu64, this->_logid);
    } else if (BdVid::STYLE_B == this->_style) {
        // 形式B：{search_id}_{cmatch}_{rank}_{click_type}_{opt_from}_{idea_id}
        std::string bd_vid_raw = StringUtils::printf_to_string(
            "%" PRIu64 "_%" PRIu16 "_%" PRIu8 "_%" PRIu32 "_%" PRIu16 "_%" PRIu64,
            this->_search_id,
            this->_cmatch,
            this->_rank_1_based,
            ClickType::from_opt_from(this->_opt_from),
            this->_opt_from,
            this->_idea_id
        );
        res = BaiduBase64::encode(
            (unsigned char *) bd_vid_raw.c_str(),
            bd_vid_raw.length()
        );
    }
    return res;
}

BdVidBuilder & BdVidBuilder::version(uint8_t version) {
    this->_version = version;
    return *this;
}

BdVidBuilder & BdVidBuilder::style(uint8_t style) {
    this->_style = style;
    return *this;
}

BdVidBuilder & BdVidBuilder::logid(uint64_t logid) {
    this->_logid = logid;
    return *this;
}

BdVidBuilder & BdVidBuilder::search_id_hex(const std::string & search_id_hex) {
    char *end = nullptr;
    uint64_t search_id = std::strtoull(search_id_hex.c_str(), &end, 16);
    return BdVidBuilder::search_id(search_id);
}

BdVidBuilder & BdVidBuilder::search_id(uint64_t search_id) {
    this->_search_id = search_id;
    return *this;
}

BdVidBuilder & BdVidBuilder::cmatch(uint16_t cmatch) {
    this->_cmatch = cmatch;
    return *this;
}

BdVidBuilder & BdVidBuilder::rank_0_based(uint8_t rank_0_based) {
    this->_rank_1_based = rank_0_based + 1;
    return *this;
}

BdVidBuilder & BdVidBuilder::rank_1_based(uint8_t rank_1_based) {
    this->_rank_1_based = rank_1_based;
    return *this;
}

BdVidBuilder & BdVidBuilder::click_type(uint32_t click_type) {
    this->_opt_from = ClickType::to_opt_from(click_type);
    return *this;
}

BdVidBuilder & BdVidBuilder::opt_from(uint16_t opt_from) {
    this->_opt_from = opt_from;
    return *this;
}

BdVidBuilder & BdVidBuilder::idea_id(uint64_t idea_id) {
    this->_idea_id = idea_id;
    return *this;
}

BdVid BdVidBuilder::build() {
    BdVid res;
    // 有效性检查
    CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_version, res, 
        "Malformed bd_vid, undefined version.", "");

    CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_style, res, 
        "Malformed bd_vid, undefined style.", "");

    if (BdVid::STYLE_A == this->_style) {
        CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_logid, res, 
        "Malformed bd_vid, style A but undefined logid.", "");
    } else if (BdVid::STYLE_B == this->_style) {
        CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_search_id, res, 
        "Malformed bd_vid, style B but undefined search_id.", "");

        CHECK_STAT(Constants::UNDEFINED_CMATCH_VAL != this->_cmatch, res, 
        "Malformed bd_vid, style B but undefined cmatch.", "");

        CHECK_STAT(Constants::UNDEFINED_RANK_1_BASED_VAL != this->_rank_1_based, res, 
        "Malformed bd_vid, style B but undefined undefined rank.", "");

        CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_opt_from, res, 
        "Malformed bd_vid, style B but undefined undefined undefined opt_from / click_type.", "");

        CHECK_STAT(Constants::UNDEFINED_IDEA_ID_VAL != this->_idea_id, res, 
        "Malformed bd_vid, style B but undefined idea_id.", "");
    } else {
        CWARNING_LOG("Malformed bd_vid, unsupported style = %" PRIu8 ".", this->_style);
        return res;
    }
    // 字段有效，为 BdVid 各字段赋值
    res._version      = this->_version;
    res._style        = this->_style;
    res._logid        = this->_logid;
    res._search_id    = this->_search_id;
    res._cmatch       = this->_cmatch;
    res._rank_1_based = this->_rank_1_based;
    res._opt_from     = this->_opt_from;
    res._idea_id      = this->_idea_id;
    return res;
}


// BdBxst
uint8_t BdBxst::_s_output_charset = Charset::UTF8;
BdBxst BdBxst::decode(const std::string&) {
    BdBxst res;
    // TODO
    return res;
}

std::string BdBxst::encode() const {
    // Step 1. validations
    CHECK_STAT(BdBxst::VERSION_2 == this->_version, "", 
        "Malformed bd_bxst, unsupported version = %" PRIu8 ".", this->_version);

    // Step 2. pack header fields
    std::vector<unsigned char> byte_buffer;
    // protocol header
    BinaryPackUnpack::pack_uint8(byte_buffer, Constants::PROTOCOL_HEADER);
    // protocol QVF: query_id(4bit) + version(6bit) + flags(6bit)
    uint8_t protocol_qvf_hi = ((Constants::PROTOCOL_QUERY_ID_BD_BXST & 0x0f) << 4) +
        ((this->_version & 0x3c) >> 2);
    uint8_t protocol_qvf_lo = ((this->_version & 0x03) << 6) + (this->_flags & 0x3f);
    BinaryPackUnpack::pack_uint8(byte_buffer, protocol_qvf_hi);
    BinaryPackUnpack::pack_uint8(byte_buffer, protocol_qvf_lo);

    // Step 3. pack data fields
    // search_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_search_id);
    // cmatch
    BinaryPackUnpack::pack_uint16(byte_buffer, this->_cmatch);
    // rank_1_based
    BinaryPackUnpack::pack_uint8(byte_buffer, this->_rank_1_based);
    // opt_from
    BinaryPackUnpack::pack_uint16(byte_buffer, this->_opt_from);
    // user_id
    BinaryPackUnpack::pack_uint32(byte_buffer, this->_user_id);
    // word_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_word_id);
    // query_or_adqy
    BinaryPackUnpack::pack_1_byte_var_length_std_string(byte_buffer, this->_query_or_adqy);
    // passport_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_passport_id);
    // cuid
    BinaryPackUnpack::pack_1_byte_var_length_std_string(byte_buffer, this->_cuid);
    // baiduid
    BinaryPackUnpack::pack_1_byte_var_length_std_string(byte_buffer, this->_baiduid);
    // plan_id
    BinaryPackUnpack::pack_uint32(byte_buffer, this->_plan_id);
    // unit_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_unit_id);
    // idea_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_idea_id);
    // winfo_id
    BinaryPackUnpack::pack_uint64(byte_buffer, this->_winfo_id);
    // pid
    BinaryPackUnpack::pack_uint16(byte_buffer, this->_pid);
    // cid
    BinaryPackUnpack::pack_uint16(byte_buffer, this->_cid);
    // bidword
    BinaryPackUnpack::pack_1_byte_var_length_std_string(byte_buffer, this->_bidword);
    // title
    BinaryPackUnpack::pack_1_byte_var_length_std_string(byte_buffer, this->_title);
    // match_type
    BinaryPackUnpack::pack_uint16(byte_buffer, this->_match_type);

    // Step 4. calculate & pack crc32
    //  crc
    uint32_t crc32_val = CRC::calc_crc32(byte_buffer);
    BinaryPackUnpack::pack_uint32(byte_buffer, crc32_val);

    // Step 5. encode into baiduBase64
    std::string res = BaiduBase64::encode(byte_buffer);

    return res;
}

BdBxstBuilder & BdBxstBuilder::input_charset(uint8_t input_charset) {
    this->_input_charset = input_charset;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::version(uint8_t version) {
    this->_version = version;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::search_id_hex(const std::string & search_id_hex) {
    char *end = nullptr;
    uint64_t search_id = std::strtoull(search_id_hex.c_str(), &end, 16);
    return BdBxstBuilder::search_id(search_id);
}

BdBxstBuilder & BdBxstBuilder::search_id(uint64_t search_id) {
    this->_search_id = search_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::cmatch(uint16_t cmatch) {
    this->_cmatch = cmatch;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::rank_0_based(uint8_t rank_0_based) {
    this->_rank_1_based = rank_0_based + 1;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::rank_1_based(uint8_t rank_1_based) {
    this->_rank_1_based = rank_1_based;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::opt_from(uint16_t opt_from) {
    this->_opt_from = opt_from;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::user_id(uint32_t user_id) {
    this->_user_id = user_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::word_id(uint64_t word_id) {
    this->_word_id = word_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::query_or_adqy(const std::string & query_or_adqy) {
    this->_query_or_adqy = query_or_adqy;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::passport_id(uint64_t passport_id) {
    this->_passport_id = passport_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::cuid(const std::string & cuid) {
    this->_cuid = cuid;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::baiduid(const std::string & baiduid) {
    this->_baiduid = baiduid;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::plan_id(uint32_t plan_id) {
    this->_plan_id = plan_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::unit_id(uint64_t unit_id) {
    this->_unit_id = unit_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::idea_id(uint64_t idea_id) {
    this->_idea_id = idea_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::winfo_id(uint64_t winfo_id) {
    this->_winfo_id = winfo_id;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::pid(uint16_t pid) {
    this->_pid = pid;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::cid(uint16_t cid) {
    this->_cid = cid;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::bidword(const std::string & bidword) {
    this->_bidword = bidword;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::title(const std::string & title) {
    this->_title = title;
    return *this;
}

BdBxstBuilder & BdBxstBuilder::match_type(uint16_t match_type) {
    this->_match_type = match_type;
    return *this;
}

BdBxst BdBxstBuilder::build() {
    BdBxst res;
    // 有效性检查
    CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_input_charset, res, 
        "Malformed bd_bxst, undefined input_charset.", "");

    CHECK_STAT(!(Charset::UTF8 != this->_input_charset && Charset::GBK != this->_input_charset), res, 
        "Malformed bd_bxst, unsupported input_charset = %" PRIu8 ".", this->_input_charset);

    CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_version, res, 
        "Malformed bd_bxst, undefined version.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_search_id, res, 
        "Malformed bd_bxst, undefined search_id.", "");

    CHECK_STAT(Constants::UNDEFINED_CMATCH_VAL != this->_cmatch, res, 
        "Malformed bd_bxst, undefined cmatch.", "");

    CHECK_STAT(Constants::UNDEFINED_RANK_1_BASED_VAL != this->_rank_1_based, res, 
        "Malformed bd_bxst, undefined rank.", "");

    CHECK_STAT(Constants::UNDEFINED_OPT_FROM_VAL != this->_opt_from, res, 
        "Malformed bd_bxst, undefined opt_from.", "");
    
    CHECK_STAT(Constants::UNDEFINED_INT_VAL != this->_user_id, res, 
        "Malformed bd_bxst, undefined user_id.", "");
        
    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_word_id, res, 
        "Malformed bd_bxst, undefined word_id.", "");

    CHECK_STAT(Constants::UNDEFINED_STRING_VAL_REQUIRED != this->_query_or_adqy, res, 
        "Malformed bd_bxst, undefined query_or_adqy.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_passport_id, res, 
        "Malformed bd_bxst, undefined passport_id.", "");

    CHECK_STAT(Constants::UNDEFINED_STRING_VAL_REQUIRED != this->_cuid, res, 
        "Malformed bd_bxst, undefined cuid.", "");
        
    CHECK_STAT(Constants::UNDEFINED_STRING_VAL_REQUIRED != this->_baiduid, res, 
        "Malformed bd_bxst, undefined baiduid.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT32_VAL != this->_plan_id, res, 
        "Malformed bd_bxst, undefined plan_id.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_unit_id, res, 
        "Malformed bd_bxst, undefined unit_id.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_idea_id, res, 
        "Malformed bd_bxst, undefined idea_id.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT64_VAL != this->_winfo_id, res, 
        "Malformed bd_bxst, undefined winfo_id.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT16_VAL != this->_pid, res, 
        "Malformed bd_bxst, undefined pid.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT16_VAL != this->_cid, res, 
        "Malformed bd_bxst, undefined cid.", "");

    CHECK_STAT(Constants::UNDEFINED_STRING_VAL_REQUIRED != this->_bidword, res, 
        "Malformed bd_bxst, undefined bidword.", "");

    CHECK_STAT(Constants::UNDEFINED_STRING_VAL_REQUIRED != this->_title, res, 
        "Malformed bd_bxst, undefined title.", "");

    CHECK_STAT(Constants::UNDEFINED_UINT16_VAL != this->_match_type, res, 
        "Malformed bd_bxst, undefined match_type.", "");

    // 字符串编码
    if (Charset::UTF8 == this->_input_charset) {
        this->_flags = this->_flags & 0xfe; // & 1111 1110
    } else { // Charset::GBK == this->_input_charset
        this->_flags = this->_flags | 0x01; // | 0000 0001
    }
    // 字段有效，为 BdBxst 各字段赋值
    res._version       = this->_version;
    res._flags         = this->_flags;
    res._search_id     = this->_search_id;
    res._cmatch        = this->_cmatch;
    res._rank_1_based  = this->_rank_1_based;
    res._opt_from      = this->_opt_from;
    res._user_id       = this->_user_id;
    res._word_id       = this->_word_id;
    res._query_or_adqy = this->_query_or_adqy;
    res._passport_id   = this->_passport_id;
    res._cuid          = this->_cuid;
    res._baiduid       = this->_baiduid;
    res._plan_id       = this->_plan_id;
    res._unit_id       = this->_unit_id;
    res._idea_id       = this->_idea_id;
    res._winfo_id      = this->_winfo_id;
    res._pid           = this->_pid;
    res._cid           = this->_cid;
    res._bidword       = this->_bidword;
    res._title         = this->_title;
    res._match_type    = this->_match_type;
    return res;
}

} // namespace feedas
} // namespace feed
