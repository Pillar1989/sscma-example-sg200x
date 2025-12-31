#pragma once

#include <string>
#include <vector>
#include <array>

enum class RunMode {
    SINGLE = 0,
    SERIAL = 1,
    PARALLEL_INDEPENDENT = 2,
    PARALLEL_SYNC = 3
};

struct ModelConfig {
    std::string id;
    std::string name;
    std::string uri;
    std::string preprocess_lua;
    std::string post_lua;
    int algorithm = 0;
    bool websocket = false;
    
    struct PreprocessConfig {
        int input_width = 640;
        int input_height = 640;
        std::string input_format = "RGB";
        bool letterbox = true;
        std::array<float, 3> mean = {0, 0, 0};
        std::array<float, 3> std = {1, 1, 1};
    } preprocess;
    
    float threshold = 0.5f;
    float iou_threshold = 0.45f;
    std::vector<std::string> labels;
};

struct PipelineConfig {
    RunMode mode = RunMode::SERIAL;
    std::vector<ModelConfig> models;
    bool share_frame_buffer = true;
    uint64_t sync_timeout_ms = 1000;
};

struct ModelResult {
    std::string model_id;
    bool success = false;
    int result_count = 0;
    std::string json_output;
    uint64_t timestamp = 0;
};

struct PipelineResult {
    std::vector<ModelResult> results;
    uint64_t total_time_ms = 0;
    bool success = true;
};
