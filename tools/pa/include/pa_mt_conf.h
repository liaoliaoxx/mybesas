#pragma once

#include <unordered_map>
#include <vector>

#include "requirement.pb.h"
#include "pa_common_types.pb.h"

namespace feed {
namespace feedas {

// MtConfModuleData管理所有mt的配置
// 每个mt都有独立的样式需求IdeaRequirement和物料模板MtContent文件

// mt物料模板，最大10240字节
class PaMtContent {
public:
    friend class PaMtConfData;
public:
    PaMtContent() {}
    virtual ~PaMtContent() {}

    // 重载mt物料模板
    int reload(const char* dir, const char* fname);

private:
    std::string _mt_content;
};

// mt对idea的样式要求，最大4096字节，反序列化为PB结构
class PaMtRequirement {
public:
    friend class PaMtConfData;
public:
    PaMtRequirement():
        _is_download_mt(false),
        _is_slide_mt(false),
        _is_video_mt(false),
        _is_1_n_mt(false),
        _feedas_mt_id(0),
        _is_product_mt(false),
        _image_width_requirement(0),
        _image_height_requirement(0)
    {}
    virtual ~PaMtRequirement() {}

    // 重载idea样式要求
    int reload(const char* dir, const char* fname);

    int image_size() const {
        return _idea_requirement.image_size();
    }

    int min_product_num() const {
        return std::max(_idea_requirement.product_num(), _idea_requirement.min_product_num());
    }

    int max_product_num() const {
        return std::max(_idea_requirement.product_num(), _idea_requirement.max_product_num());
    }

    const pa::dsp::requirement::IdeaRequirement& idea_requirement() const {
        return _idea_requirement;
    }
    const std::string& pic_item_tmpl() const {
        return _idea_requirement.pic_item_tmpl();
    }
    const std::unordered_map<std::string, pa::dsp::requirement::Image>&
        image_requirement_map() const {
        return _image_requirement_map;
    }
    const std::unordered_map<std::string, pa::dsp::requirement::Text>&
        text_requirement_map() const {
        return _text_requirement_map;
    }
    const std::unordered_map<std::string, pa::dsp::requirement::Text>&
        url_requirement_map() const {
        return _url_requirement_map;
    }
    const std::unordered_map<std::string, int>& key_type_map() const {
        return _key_type_map;
    }
    const uint32_t image_width_requirement() const {
        return _image_width_requirement;
    }
    const uint32_t image_height_requirement() const {
        return _image_height_requirement;
    }
    bool is_download_mt() const {
        return _is_download_mt;
    }
    bool is_slide_mt() const {
        return _is_slide_mt;
    }
    bool is_video_mt() const {
        return _is_video_mt;
    }
    bool is_1_n_mt() const {
        return _is_1_n_mt;
    }
    uint64_t feedas_mt_id() const {
        return _feedas_mt_id;
    }
    bool is_product_mt() const {
        return _is_product_mt;
    }

private:
    pa::dsp::requirement::IdeaRequirement _idea_requirement;
    std::unordered_map<std::string, pa::dsp::requirement::Image> _image_requirement_map;
    std::unordered_map<std::string, pa::dsp::requirement::Text> _text_requirement_map;
    std::unordered_map<std::string, pa::dsp::requirement::Text> _url_requirement_map;
    std::unordered_map<std::string, int> _key_type_map;
    // mt对图片width和height的要求
    // 目前单个mt对图片的size只有一种
    uint32_t _image_width_requirement;
    uint32_t _image_height_requirement;
    bool _is_download_mt;
    bool _is_slide_mt;
    bool _is_video_mt;
    bool _is_1_n_mt;
    uint64_t _feedas_mt_id;
    bool _is_product_mt;
};

// 一个mt配置的所有信息
struct PaMt {
    uint64_t mt_id;
    PaMtContent mt_content_data;
    PaMtRequirement mt_requirement_data;
};

// 管理所有mt配置
class PaMtConfData {
public:
    PaMtConfData() {}
    virtual ~PaMtConfData() {
        for (auto iter = _mt_dict.begin(); iter != _mt_dict.end(); iter++) {
            delete iter->second;
        }
    }

    // 获取mt_id对应的物料模板
    const char* get_mt_content(uint64_t mt_id);

    // 获取mt_id对应的样式要求
    const PaMtRequirement* get_mt_requirement(uint64_t mt_id);

    // 根据AsConf::mt_conf()生成_mt_dict
    // 调用每个MT的mt_content_data、mt_requirement_data的reload函数重载
    int init();
    int load(yacl::YaclConfPtr<PaMtConf>& mt_conf);
    // mt conf不再支持reload
    int reload();

    const std::vector<uint64_t>& convert_mt_to_pa(uint64_t mt_id) {
        return _feedas_2_mt_map[mt_id];
    }
    const std::vector<uint64_t>* convert_mt_to_pa_new(uint64_t mt_id) const {
        auto it = _feedas_2_mt_map.find(mt_id);
        return it != _feedas_2_mt_map.end() ?  &(it->second) : NULL;
    }
private:
    std::unordered_map<uint64_t, PaMt*> _mt_dict;
    std::unordered_map<uint64_t, std::vector<uint64_t> > _feedas_2_mt_map;
};

// mt转置信息
struct PaMtTransInfo {
    // 转置后的pa_mt_id
    uint64_t target_mt_id;
    // 转置类型
    uint32_t mt_trans_type;
    // 转置后mt对idea的字段要求信息
    const PaMtRequirement* p_mt_requirement;

    PaMtTransInfo() {
        clear();
    }

    void clear() {
        target_mt_id = 0;
        mt_trans_type = 0;
        p_mt_requirement = NULL;
    }
};

} // namespace feedas
} // namespace feed
