#pragma once

#include <cstdint>
#include <array>
#include <vector>
#include <memory>

class TensorView;
class ResultBuilder;

struct BBox {
    float x1, y1, x2, y2;
    float score;
    int class_id;
    
    float area() const { return (x2 - x1) * (y2 - y1); }
};

struct BBoxArray {
    std::vector<BBox> boxes;
    int capacity;
    int count;
    
    void init(int cap) {
        capacity = cap;
        count = 0;
        boxes.resize(cap);
    }
    
    void clear() { count = 0; }
    
    BBox* add() {
        if (count < capacity) {
            BBox& box = boxes[count];
            box.x1 = box.y1 = box.x2 = box.y2 = 0;
            box.score = 0;
            box.class_id = -1;
            return &box;
        }
        return nullptr;
    }
    
    BBox* get(int idx) {
        return (idx >= 0 && idx < count) ? &boxes[idx] : nullptr;
    }
};

struct Keypoint {
    float x, y;
    float score;
};

struct KeypointArray {
    std::vector<Keypoint> keypoints;
    int count;
    
    void init(int cap) {
        count = 0;
        keypoints.resize(cap);
    }
    
    void add(float x, float y, float score) {
        if (count < static_cast<int>(keypoints.size())) {
            keypoints[count++] = {x, y, score};
        }
    }
};

class NativeOps {
public:
    static NativeOps& getInstance() {
        static NativeOps instance;
        return instance;
    }
    
    void sigmoid(float* data, int32_t size);
    
    void softmax(float* data, int32_t size, int32_t axis = 1);
    
    void dequantize(const int8_t* input, float* output,
                    int32_t size, float scale, int32_t zero_point);
    
    void decode_boxes(const void* output, const std::array<int, 4>& shape,
                      int img_w, int img_h, BBoxArray* boxes,
                      float conf_thresh = 0.5f);
    
    void nms(const BBoxArray* input, std::vector<int>& keep,
             float iou_thresh = 0.45f);
    
    float iou(const BBox* a, const BBox* b);
    
    void decode_keypoints(const void* output, const std::array<int, 4>& shape,
                          int num_points, int img_w, int img_h,
                          KeypointArray* keypoints,
                          float conf_thresh = 0.5f);
    
    void argmax_2d(const float* input, int num_classes,
                   int height, int width, int32_t* output);
    
    void top_k(const float* scores, int num_elements, int k,
               float* topk_scores, int32_t* topk_indices);
    
private:
    NativeOps() = default;
    ~NativeOps() = default;
    
    NativeOps(const NativeOps&) = delete;
    NativeOps& operator=(const NativeOps&) = delete;
    
    static float sigmoid_float(float x);
    static float sigmoid_fast(float x);
};
