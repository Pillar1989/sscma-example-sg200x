#include "result_builder.h"
#include <cstring>
#include <sstream>
#include <iomanip>

ResultBuilder::ResultBuilder() = default;

ResultBuilder::~ResultBuilder() {
    clear();
}

int ResultBuilder::add_box(float x, float y, float w, float h, 
                           float score, int class_id, const char* label) {
    BBox box;
    box.x1 = x;
    box.y1 = y;
    box.x2 = x + w;
    box.y2 = y + h;
    box.score = score;
    box.class_id = class_id;
    
    boxes_.push_back(box);
    ++count_;
    
    return count_;
}

int ResultBuilder::add_keypoint(float x, float y, float score, int point_id) {
    (void)point_id;
    Keypoint kp;
    kp.x = x;
    kp.y = y;
    kp.score = score;
    
    keypoints_.push_back(kp);
    ++count_;
    
    return count_;
}

int ResultBuilder::add_mask(const int32_t* data, int width, int height) {
    Mask mask;
    mask.data = data;
    mask.width = width;
    mask.height = height;
    
    masks_.push_back(mask);
    ++count_;
    
    return count_;
}

int ResultBuilder::set_custom_data(const char* key, const void* data, size_t size) {
    (void)key;
    (void)data;
    (void)size;
    ++count_;
    return count_;
}

std::string ResultBuilder::to_json() const {
    std::ostringstream ss;
    
    ss << "{\"boxes\":[";
    for (size_t i = 0; i < boxes_.size(); ++i) {
        if (i > 0) ss << ",";
        const auto& b = boxes_[i];
        ss << "{\"x\":" << b.x1 
           << ",\"y\":" << b.y1 
           << ",\"w\":" << (b.x2 - b.x1) 
           << ",\"h\":" << (b.y2 - b.y1)
           << ",\"score\":" << std::fixed << std::setprecision(6) << b.score
           << ",\"class_id\":" << b.class_id << "}";
    }
    ss << "],\"count\":" << count_ << "}";
    
    return ss.str();
}

void ResultBuilder::clear() {
    boxes_.clear();
    keypoints_.clear();
    masks_.clear();
    count_ = 0;
}
