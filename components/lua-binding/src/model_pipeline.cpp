#include "model_pipeline.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"

#include <chrono>

bool ModelPipeline::initialize(const PipelineConfig& config) {
    config_ = config;
    
    models_.reserve(config_.models.size());
    
    for (const auto& model_config : config_.models) {
        auto instance = std::make_unique<ModelInstance>();
        
        if (!instance->initialize(model_config)) {
            return false;
        }
        
        models_.push_back(std::move(instance));
    }
    
    running_ = true;
    return true;
}

void ModelPipeline::shutdown() {
    for (auto& model : models_) {
        if (model) {
            model->shutdown();
        }
    }
    models_.clear();
    running_ = false;
}

PipelineResult ModelPipeline::run(const ImageData& input) {
    switch (config_.mode) {
        case RunMode::SERIAL:
            return run_serial(input);
        case RunMode::PARALLEL_INDEPENDENT:
            return run_parallel_independent(input);
        case RunMode::PARALLEL_SYNC:
            return run_parallel_sync(input);
        default:
            return run_serial(input);
    }
}

PipelineResult ModelPipeline::run_serial(const ImageData& input) {
    PipelineResult result;
    auto start = std::chrono::high_resolution_clock::now();
    
    std::unique_ptr<ImageView> current_image = std::make_unique<ImageView>(
        input.data, input.width, input.height, input.channels, 
        static_cast<ImageFormat>(input.format));
    
    for (size_t i = 0; i < models_.size(); ++i) {
        ModelResult model_result;
        model_result.model_id = models_[i]->get_id();
        model_result.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now().time_since_epoch()).count();
        
        if (models_[i]) {
            auto tensor = models_[i]->run_preprocess(current_image.get());
            
            ResultBuilder builder;
            int count = models_[i]->run_postprocess(tensor.get(), &builder);
            
            model_result.success = (count >= 0);
            model_result.result_count = count;
            model_result.json_output = builder.to_json();
            
            if (i < models_.size() - 1 && tensor) {
                current_image = tensor->cast_data<uint8_t>() 
                    ? std::make_unique<ImageView>(tensor->data(), 640, 640, 3, ImageFormat::RGB)
                    : std::make_unique<ImageView>(nullptr, 0, 0, 0, ImageFormat::UNKNOWN);
            }
        }
        
        result.results.push_back(model_result);
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    result.success = true;
    
    return result;
}

PipelineResult ModelPipeline::run_parallel_independent(const ImageData& input) {
    PipelineResult result;
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::future<ModelResult>> futures;
    futures.reserve(models_.size());
    
    for (size_t i = 0; i < models_.size(); ++i) {
        auto future = std::async(std::launch::async, [this, i, &input]() {
            ModelResult model_result;
            model_result.model_id = models_[i]->get_id();
            model_result.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch()).count();
            
            if (models_[i]) {
                std::unique_ptr<ImageView> image = std::make_unique<ImageView>(
                    input.data, input.width, input.height, input.channels,
                    static_cast<ImageFormat>(input.format));
                
                auto tensor = models_[i]->run_preprocess(image.get());
                ResultBuilder builder;
                int count = models_[i]->run_postprocess(tensor.get(), &builder);
                
                model_result.success = (count >= 0);
                model_result.result_count = count;
                model_result.json_output = builder.to_json();
            }
            
            return model_result;
        });
        futures.push_back(std::move(future));
    }
    
    for (auto& future : futures) {
        result.results.push_back(future.get());
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    result.success = true;
    
    return result;
}

PipelineResult ModelPipeline::run_parallel_sync(const ImageData& input) {
    PipelineResult result;
    auto start = std::chrono::high_resolution_clock::now();
    
    std::vector<std::future<ModelResult>> futures;
    std::barrier sync_barrier(models_.size());
    futures.reserve(models_.size());
    
    for (size_t i = 0; i < models_.size(); ++i) {
        auto future = std::async(std::launch::async, [this, i, &input, &sync_barrier]() {
            ModelResult model_result;
            model_result.model_id = models_[i]->get_id();
            
            if (models_[i]) {
                std::unique_ptr<ImageView> image = std::make_unique<ImageView>(
                    input.data, input.width, input.height, input.channels,
                    static_cast<ImageFormat>(input.format));
                
                auto tensor = models_[i]->run_preprocess(image.get());
                ResultBuilder builder;
                int count = models_[i]->run_postprocess(tensor.get(), &builder);
                
                model_result.success = (count >= 0);
                model_result.result_count = count;
                model_result.json_output = builder.to_json();
            }
            
            model_result.timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::high_resolution_clock::now().time_since_epoch()).count();
            
            sync_barrier.arrive_and_wait();
            
            return model_result;
        });
        futures.push_back(std::move(future));
    }
    
    for (auto& future : futures) {
        result.results.push_back(future.get());
    }
    
    auto end = std::chrono::high_resolution_clock::now();
    result.total_time_ms = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
    result.success = true;
    
    return result;
}

bool ModelPipeline::update_model_config(size_t index, const ModelConfig& config) {
    if (index >= models_.size()) {
        return false;
    }
    
    models_[index]->shutdown();
    return models_[index]->initialize(config);
}
