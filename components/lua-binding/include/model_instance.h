#pragma once

#include "model_config.h"
#include "script_context.h"
#include "native_ops.h"

class ModelInstance {
public:
    bool initialize(const ModelConfig& config);
    void shutdown();
    
    std::unique_ptr<TensorView> run_preprocess(ImageView* image);
    int run_postprocess(TensorView* tensor, ResultBuilder* builder);
    
    const ModelConfig& get_config() const { return config_; }
    ScriptContext* get_script_context() { return script_ctx_.get(); }
    const std::string& get_id() const { return config_.id; }
    bool is_initialized() const { return initialized_; }
    
private:
    ModelConfig config_;
    std::unique_ptr<ScriptContext> script_ctx_;
    NativeOps ops_;
    bool initialized_ = false;
};
