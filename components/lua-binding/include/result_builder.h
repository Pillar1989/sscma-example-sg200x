#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>
#include "native_ops.h"

struct Mask {
    const int32_t* data;
    int width;
    int height;
};

class ResultBuilder {
public:
    ResultBuilder();
    ~ResultBuilder();
    
    int add_box(float x, float y, float w, float h, 
                float score, int class_id, const char* label);
    
    int add_keypoint(float x, float y, float score, int point_id);
    
    int add_mask(const int32_t* data, int width, int height);
    
    int set_custom_data(const char* key, const void* data, size_t size);
    
    int get_count() const { return count_; }
    const auto& get_boxes() const { return boxes_; }
    const auto& get_keypoints() const { return keypoints_; }
    
    std::string to_json() const;
    void clear();
    
private:
    std::vector<BBox> boxes_;
    std::vector<Keypoint> keypoints_;
    std::vector<Mask> masks_;
    int count_ = 0;
};

using ResultBuilderPtr = std::shared_ptr<ResultBuilder>;
