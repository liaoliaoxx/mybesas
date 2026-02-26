
#include <algorithm>
#include "json_to_pb.h"
#include "feedas_process_data.h"
#include "feedas_defines.h" 
#include "pa_constants.h"
#include "pa_mt_conf.h"

namespace feed {
namespace feedas {

int PaMtContent::reload(const char* dir, const char* fname) {
    char file_name[FULL_PATH_LENGTH + 1];
    int len = snprintf(file_name, FULL_PATH_LENGTH, "%s/%s", dir, fname);
    if (len <= 0 || len >= FULL_PATH_LENGTH) {
        CFATAL_LOG("module data gen conf file failed [%s/%s].", dir, fname);
        return -1;
    }
    FILE* file = fopen(file_name, "r");
    if (file == NULL) {
        CFATAL_LOG("[mt_content] reload could not open file %s", file_name);
        return -1;
    }

    char* buf = new char[MAX_FINAL_MT_CONTENT_LEN + 1];
    len = fread(buf, 1, MAX_FINAL_MT_CONTENT_LEN, file);

    if (ferror(file) || len >= MAX_FINAL_MT_CONTENT_LEN || len == 0) {
        CFATAL_LOG("[mt_content] reload failed.content is too large.[%s]", file_name);
        fclose(file);
        delete[] buf;
        buf = nullptr;
        return -1;
    }
    fclose(file);

    buf[len] = '\0';
    _mt_content.assign(buf);
    _mt_content.erase(std::remove(_mt_content.begin(), _mt_content.end(), '\n'),
                      _mt_content.end());
    _mt_content.erase(std::remove(_mt_content.begin(), _mt_content.end(), ' '),
                      _mt_content.end());
    _mt_content.erase(std::remove(_mt_content.begin(), _mt_content.end(), '\t'),
                      _mt_content.end());
    if (buf) {
        delete [] buf;
        buf = nullptr;
    }
    
    return 0;
}

int PaMtRequirement::reload(const char* dir, const char* fname) {
    char file_name[FULL_PATH_LENGTH + 1];
    int len = snprintf(file_name, FULL_PATH_LENGTH, "%s/%s", dir, fname);
    if (len <= 0 || len >= FULL_PATH_LENGTH) {
        CFATAL_LOG("module data gen conf file failed [%s/%s].", dir, fname);
        return -1;
    }
    FILE* file = fopen(file_name, "r");
    if (file == NULL) {
        CFATAL_LOG("[idea_requirement] reload could not open file %s", file_name);
        return -1;
    }

    char idea_requirement[MAX_IDEA_REQUIREMENT_LEN];
    len = fread(idea_requirement, 1, MAX_IDEA_REQUIREMENT_LEN, file);

    if (ferror(file) || len >= MAX_IDEA_REQUIREMENT_LEN || len == 0) {
        CFATAL_LOG("[idea_requirement] reload failed.content is too large.[%s]", file_name);
        fclose(file);
        return -1;
    }
    fclose(file);

    idea_requirement[len] = '\0';

    _text_requirement_map.clear();
    _url_requirement_map.clear();
    _image_requirement_map.clear();
    _key_type_map.clear();

    // 解析proto
    if (!JsonToProtoMessage(std::string(idea_requirement), &_idea_requirement)) {
        CFATAL_LOG("[idea_requirement] parse requirement failed.[%s]", file_name);
        return -1;
    }
    for (int i = 0; i < _idea_requirement.fields_size(); ++i) {
        const pa::dsp::requirement::Field& field = _idea_requirement.fields(i);
        if (field.has_text()) {
            _text_requirement_map[field.text().key()] = field.text();
             _key_type_map[field.text().key()] = pa::dsp::interface::TEXT;
        } else if (field.has_url()) {
            _url_requirement_map[field.url().key()] = field.url();
             _key_type_map[field.url().key()] = pa::dsp::interface::URL;
        } else if (field.has_image()) {
            _image_requirement_map[field.image().key()] = field.image();
            _key_type_map[field.image().key()] = pa::dsp::interface::IMAGE;
            if (_image_width_requirement == 0 &&
                _image_height_requirement == 0) {
                _image_width_requirement = field.image().width();
                _image_height_requirement = field.image().height();
                CDEBUG_LOG("image_width_requirement:%u, image_height_requirement:%u",
                    _image_width_requirement, _image_height_requirement);
            }
        }
    }

    return 0;
}

int PaMtConfData::init() {
    return 0;
}

int PaMtConfData::load(yacl::YaclConfPtr<PaMtConf>& mt_conf) {
    CWARNING_LOG("start reload mt_conf_module_data");

    int ret = 0;

    // 读取mt_conf配置，更新_mt_dict
    for (int i = 0; i < mt_conf->mt_items_size(); ++i) {
        const feed::feedas::PaMtConf_Item& item = mt_conf->mt_items(i);

        PaMt* mt = new PaMt;
        mt->mt_id = item.mt_id();

        if (mt->mt_content_data.reload(
                item.template_dir().c_str(), item.template_fname().c_str()) != 0) {
            CFATAL_LOG("init mt [%lu] template failed.", item.mt_id());
            delete mt;
            ret = -1;
            continue;
        }

        if (mt->mt_requirement_data.reload(
                item.requirement_dir().c_str(), item.requirement_fname().c_str()) != 0) {
            CFATAL_LOG("init mt [%lu] idea requirement failed.", item.mt_id());
            delete mt;
            ret = -1;
            continue;
        }

        CWARNING_LOG("find new mt. [%lu]", mt->mt_id);
        _mt_dict[mt->mt_id] = mt;

        mt->mt_requirement_data._is_download_mt = item.is_download_mt();
        mt->mt_requirement_data._is_slide_mt = item.is_slide_mt();
        mt->mt_requirement_data._is_video_mt = item.is_video_mt();
        mt->mt_requirement_data._is_1_n_mt = item.is_1_n_mt();
        mt->mt_requirement_data._feedas_mt_id = item.feedas_mt_id();
        _feedas_2_mt_map[item.feedas_mt_id()].emplace_back(mt->mt_id);
        mt->mt_requirement_data._is_product_mt = item.is_product_mt();
    }

    CWARNING_LOG("end reload mt_conf_module_data");
    return ret;
}

int PaMtConfData::reload() {
    return 0;
}

const char* PaMtConfData::get_mt_content(uint64_t mt_id) {
    auto iter = _mt_dict.find(mt_id);
    if (iter != _mt_dict.end()) {
        return iter->second->mt_content_data._mt_content.c_str();
    }

    return NULL;
}

const PaMtRequirement* PaMtConfData::get_mt_requirement(uint64_t mt_id) {
    auto iter = _mt_dict.find(mt_id);
    if (iter != _mt_dict.end()) {
        return &(iter->second->mt_requirement_data);
    }

    return NULL;
}

} // namespace feedas
} // namespace feed
