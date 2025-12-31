#pragma once

#include "model_config.h"
#include "model_instance.h"
#include "image_view.h"

#include <memory>
#include <vector>
#include <thread>
#include <future>
#include <mutex>
#include <condition_variable>
#include <atomic>

class ModelPipeline {
public:
    bool initialize(const PipelineConfig& config);
    void shutdown();
    
    PipelineResult run(const ImageData& input);
    
    RunMode get_mode() const { return config_.mode; }
    const PipelineConfig& get_config() const { return config_; }
    size_t get_model_count() const { return models_.size(); }
    
    bool update_model_config(size_t index, const ModelConfig& config);
    
private:
    PipelineResult run_serial(const ImageData& input);
    PipelineResult run_parallel_independent(const ImageData& input);
    PipelineResult run_parallel_sync(const ImageData& input);
    
    PipelineConfig config_;
    std::vector<std::unique_ptr<ModelInstance>> models_;
    std::atomic<bool> running_{false};
};
