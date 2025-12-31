#include "native_ops.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

float NativeOps::sigmoid_float(float x) {
    return 1.0f / (1.0f + std::exp(-x));
}

float NativeOps::sigmoid_fast(float x) {
    if (x < 0) {
        x = -x;
        return sigmoid_float(-x);
    }
    
    if (x > 0) {
        float e = std::exp(-x);
        return 1.0f / (1.0f + e);
    }
    
    return 0.5f;
}

void NativeOps::sigmoid(float* data, int32_t size) {
    for (int32_t i = 0; i < size; ++i) {
        data[i] = sigmoid_fast(data[i]);
    }
}

void NativeOps::softmax(float* data, int32_t size, int32_t axis) {
    (void)axis;
    
    float max_val = std::numeric_limits<float>::lowest();
    for (int32_t i = 0; i < size; ++i) {
        max_val = std::max(max_val, data[i]);
    }
    
    float sum = 0.0f;
    for (int32_t i = 0; i < size; ++i) {
        data[i] = std::exp(data[i] - max_val);
        sum += data[i];
    }
    
    if (sum > 0) {
        for (int32_t i = 0; i < size; ++i) {
            data[i] /= sum;
        }
    }
}

void NativeOps::dequantize(const int8_t* input, float* output,
                           int32_t size, float scale, int32_t zero_point) {
    for (int32_t i = 0; i < size; ++i) {
        output[i] = static_cast<float>(input[i] - zero_point) * scale;
    }
}

void NativeOps::decode_boxes(const void* output, const std::array<int, 4>& shape,
                             int img_w, int img_h, BBoxArray* boxes,
                             float conf_thresh) {
    const float* data = static_cast<const float*>(output);
    
    int batch = shape[0];
    int num_anchors = shape[2] * shape[3];
    int num_classes = shape[1] - 5;
    
    boxes->clear();
    
    for (int n = 0; n < batch; ++n) {
        int base_offset = n * shape[1] * num_anchors;
        
        for (int a = 0; a < num_anchors; ++a) {
            int obj_offset = base_offset + 4 * num_anchors + a;
            float obj_conf = data[obj_offset];
            
            if (obj_conf < conf_thresh) continue;
            
            float max_conf = conf_thresh;
            int max_class = 0;
            
            for (int c = 0; c < num_classes; ++c) {
                int class_offset = base_offset + (5 + c) * num_anchors + a;
                float conf = data[class_offset] * obj_conf;
                
                if (conf > max_conf) {
                    max_conf = conf;
                    max_class = c;
                }
            }
            
            if (max_conf < conf_thresh) continue;
            
            float tx = data[base_offset + 0 * num_anchors + a];
            float ty = data[base_offset + 1 * num_anchors + a];
            float tw = data[base_offset + 2 * num_anchors + a];
            float th = data[base_offset + 3 * num_anchors + a];
            
            int grid_x = a % shape[3];
            int grid_y = a / shape[3];
            
            float cx = (grid_x + sigmoid_float(tx)) / static_cast<float>(shape[3]);
            float cy = (grid_y + sigmoid_float(ty)) / static_cast<float>(shape[2]);
            
            float bw = std::exp(tw);
            float bh = std::exp(th);
            
            cx *= img_w;
            cy *= img_h;
            bw *= img_w;
            bh *= img_h;
            
            BBox* box = boxes->add();
            if (box) {
                box->x1 = cx - bw * 0.5f;
                box->y1 = cy - bh * 0.5f;
                box->x2 = cx + bw * 0.5f;
                box->y2 = cy + bh * 0.5f;
                box->score = max_conf;
                box->class_id = max_class;
            }
        }
    }
}

void NativeOps::nms(const BBoxArray* input, std::vector<int>& keep,
                    float iou_thresh) {
    keep.clear();
    
    if (input->count <= 0) return;
    
    std::vector<int> order(input->count);
    std::iota(order.begin(), order.end(), 0);
    
    std::sort(order.begin(), order.end(), [input](int i, int j) {
        return input->boxes[i].score > input->boxes[j].score;
    });
    
    std::vector<bool> suppressed(input->count, false);
    
    for (size_t i = 0; i < order.size(); ++i) {
        int idx = order[i];
        
        if (suppressed[idx]) continue;
        
        keep.push_back(idx);
        
        for (size_t j = i + 1; j < order.size(); ++j) {
            int other = order[j];
            
            if (suppressed[other]) continue;
            
            float iou_val = iou(&input->boxes[idx], &input->boxes[other]);
            if (iou_val >= iou_thresh) {
                suppressed[other] = true;
            }
        }
    }
}

float NativeOps::iou(const BBox* a, const BBox* b) {
    float inter_x1 = std::max(a->x1, b->x1);
    float inter_y1 = std::max(a->y1, b->y1);
    float inter_x2 = std::min(a->x2, b->x2);
    float inter_y2 = std::min(a->y2, b->y2);
    
    float inter_area = std::max(0.0f, inter_x2 - inter_x1) * 
                       std::max(0.0f, inter_y2 - inter_y1);
    
    float union_area = a->area() + b->area() - inter_area;
    
    return union_area > 0 ? inter_area / union_area : 0.0f;
}

void NativeOps::decode_keypoints(const void* output, const std::array<int, 4>& shape,
                                 int num_points, int img_w, int img_h,
                                 KeypointArray* keypoints,
                                 float conf_thresh) {
    const float* data = static_cast<const float*>(output);
    
    int batch = shape[0];
    int num_anchors = shape[2] * shape[3];
    int keypoint_dim = num_points * 3;
    
    keypoints->init(num_points);
    
    for (int n = 0; n < batch; ++n) {
        int base_offset = n * shape[1] * num_anchors;
        
        for (int a = 0; a < num_anchors; ++a) {
            int obj_offset = base_offset + 4 * num_anchors + a;
            float obj_conf = data[obj_offset];
            
            if (obj_conf < conf_thresh) continue;
            
            for (int kp = 0; kp < num_points; ++kp) {
                int kp_offset = base_offset + (5 + kp * 3) * num_anchors + a;
                float kp_x = data[kp_offset];
                float kp_y = data[kp_offset + num_anchors];
                float kp_conf = data[kp_offset + 2 * num_anchors];
                
                int grid_x = a % shape[3];
                int grid_y = a / shape[3];
                
                kp_x = (grid_x + sigmoid_float(kp_x)) / static_cast<float>(shape[3]);
                kp_y = (grid_y + sigmoid_float(kp_y)) / static_cast<float>(shape[2]);
                
                kp_x *= img_w;
                kp_y *= img_h;
                
                if (kp_conf * obj_conf > conf_thresh) {
                    keypoints->add(kp_x, kp_y, kp_conf * obj_conf);
                }
            }
        }
    }
}

void NativeOps::argmax_2d(const float* input, int num_classes,
                          int height, int width, int32_t* output) {
    int total = height * width;
    
    for (int i = 0; i < total; ++i) {
        int32_t max_class = 0;
        float max_val = std::numeric_limits<float>::lowest();
        
        for (int c = 0; c < num_classes; ++c) {
            float val = input[c * total + i];
            if (val > max_val) {
                max_val = val;
                max_class = c;
            }
        }
        
        output[i] = max_class;
    }
}

void NativeOps::top_k(const float* scores, int num_elements, int k,
                      float* topk_scores, int32_t* topk_indices) {
    std::vector<std::pair<float, int32_t>> pairs;
    pairs.reserve(num_elements);
    
    for (int32_t i = 0; i < num_elements; ++i) {
        pairs.emplace_back(scores[i], i);
    }
    
    std::partial_sort(pairs.begin(), pairs.begin() + k, pairs.end(),
                      [](const auto& a, const auto& b) {
                          return a.first > b.first;
                      });
    
    for (int i = 0; i < k; ++i) {
        topk_scores[i] = pairs[i].first;
        topk_indices[i] = pairs[i].second;
    }
}
