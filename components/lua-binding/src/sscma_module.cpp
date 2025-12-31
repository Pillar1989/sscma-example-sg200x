#include "native_ops.h"
#include <vector>
#include <algorithm>
#include <cmath>
#include <array>
#include <map>
#include "LuaIntf.h"
#include "result_builder.h"

static void sscma_sigmoid(float* data, int size) {
    NativeOps::getInstance().sigmoid(data, size);
}

static void sscma_softmax(float* data, int axis) {
    NativeOps::getInstance().softmax(data, 1, axis);
}

static void sscma_dequantize(const int8_t* input, float* output, int size, double scale, int zero_point) {
    NativeOps::getInstance().dequantize(input, output, size, (float)scale, zero_point);
}

static std::vector<int> sscma_nms(BBoxArray* boxes, double iou_threshold) {
    std::vector<int> kept;
    NativeOps::getInstance().nms(boxes, kept, (float)iou_threshold);
    return kept;
}

static float sscma_iou(BBoxArray* a, BBoxArray* b) {
    return NativeOps::getInstance().iou(a->get(0), b->get(0));
}

static BBoxArray* sscma_decode_yolo(void* tensor, int num_classes, double score_threshold) {
    auto result = new BBoxArray();
    result->init(100);
    std::array<int, 4> shape = {1, 85, 1, 1};
    NativeOps::getInstance().decode_boxes(tensor, shape, 640, 480, result, (float)score_threshold);
    return result;
}

static KeypointArray* sscma_decode_keypoints(void* tensor, int num_poses, int num_kpts) {
    auto result = new KeypointArray();
    result->init(num_poses * num_kpts);
    std::array<int, 4> shape = {1, 51, 1, 1};
    NativeOps::getInstance().decode_keypoints(tensor, shape, num_kpts, 640, 480, result, 0.5f);
    return result;
}

static int sscma_argmax_2d(const float* tensor, int axis, int k) {
    int32_t output;
    NativeOps::getInstance().argmax_2d(tensor, 80, 1, 1, &output);
    return output;
}

static std::vector<std::map<std::string, int>> sscma_top_k(const float* tensor, int k) {
    float topk_scores[100];
    int32_t topk_indices[100];
    NativeOps::getInstance().top_k(tensor, 80, k, topk_scores, topk_indices);
    std::vector<std::map<std::string, int>> results;
    for (int i = 0; i < k; i++) {
        results.push_back({{"score", (int)topk_scores[i]}, {"class_id", topk_indices[i]}});
    }
    return results;
}

static void bbox_array_init(BBoxArray* arr, int capacity) {
    arr->init(capacity);
}

static BBox* bbox_array_add(BBoxArray* arr) {
    return arr->add();
}

static int bbox_array_size(BBoxArray* arr) {
    return arr->count;
}

static void bbox_array_gc(BBoxArray* arr) {
    delete arr;
}

static void keypoint_array_init(KeypointArray* arr, int capacity) {
    arr->init(capacity);
}

static int keypoint_array_size(KeypointArray* arr) {
    return arr->count;
}

static void keypoint_array_gc(KeypointArray* arr) {
    delete arr;
}

static ResultBuilder* result_builder_new() {
    return new ResultBuilder();
}

static int result_builder_add_bbox(ResultBuilder* builder, float x, float y, float w, float h, float score, int class_id, const char* label) {
    return builder->add_box(x, y, w, h, score, class_id, label ? label : "");
}

static int sscma_get_result_count(ResultBuilder* builder) {
    return builder->get_count();
}

static int sscma_add_box(ResultBuilder* builder, float x, float y, float w, float h, float score, int class_id, const char* label) {
    return builder->add_box(x, y, w, h, score, class_id, label ? label : "");
}

int luaopen_sscma(lua_State* L) {
    LuaIntf::LuaBinding(L)
        .beginModule("sscma")
            .addFunction("sigmoid", &sscma_sigmoid)
            .addFunction("softmax", &sscma_softmax)
            .addFunction("dequantize", &sscma_dequantize)
            .addFunction("nms", &sscma_nms)
            .addFunction("iou", &sscma_iou)
            .addFunction("decode_yolo", &sscma_decode_yolo)
            .addFunction("decode_keypoints", &sscma_decode_keypoints)
            .addFunction("argmax_2d", &sscma_argmax_2d)
            .addFunction("top_k", &sscma_top_k)
            .addFunction("get_result_count", &sscma_get_result_count)
            .addFunction("add_box", &sscma_add_box)
        .endModule()
        .beginClass<BBoxArray>("BBoxArray")
            .addFunction("init", &bbox_array_init)
            .addFunction("add", &bbox_array_add)
            .addFunction("size", &bbox_array_size)
            .addFunction("__gc", &bbox_array_gc)
        .endClass()
        .beginClass<KeypointArray>("KeypointArray")
            .addFunction("init", &keypoint_array_init)
            .addFunction("size", &keypoint_array_size)
            .addFunction("__gc", &keypoint_array_gc)
        .endClass()
        .beginClass<ResultBuilder>("ResultBuilder")
            .addProperty("count", &ResultBuilder::get_count)
            .addFunction("add_box", &result_builder_add_bbox)
        .endClass();
    return 1;
}
