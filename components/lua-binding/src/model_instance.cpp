#include "model_instance.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"

bool ModelInstance::initialize(const ModelConfig& config) {
    config_ = config;
    
    script_ctx_ = std::make_unique<ScriptContext>();
    
    if (!config_.preprocess_lua.empty()) {
        if (!script_ctx_->load_preprocess_script(config_.preprocess_lua)) {
            return false;
        }
    }
    
    if (!config_.post_lua.empty()) {
        if (!script_ctx_->load_postprocess_script(config_.post_lua)) {
            return false;
        }
    }
    
    initialized_ = true;
    return true;
}

void ModelInstance::shutdown() {
    if (script_ctx_) {
        script_ctx_.reset();
    }
    initialized_ = false;
}

std::unique_ptr<TensorView> ModelInstance::run_preprocess(ImageView* image) {
    if (!initialized_) {
        return nullptr;
    }
    
    return script_ctx_->run_preprocess(image);
}

int ModelInstance::run_postprocess(TensorView* tensor, ResultBuilder* builder) {
    if (!initialized_) {
        return -1;
    }
    
    return script_ctx_->run_postprocess(tensor, builder);
}
