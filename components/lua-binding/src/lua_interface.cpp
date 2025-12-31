#include "lua_interface.h"
#include "script_context.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"

LuaInterface::LuaInterface() {
    ctx_ = std::make_unique<ScriptContext>();
}

LuaInterface::~LuaInterface() = default;

bool LuaInterface::initialize() {
    return ctx_ != nullptr;
}

bool LuaInterface::loadScript(const std::string& path, ScriptType type) {
    if (!ctx_) return false;
    
    if (type == ScriptType::PREPROCESS) {
        return ctx_->load_preprocess_script(path);
    } else {
        return ctx_->load_postprocess_script(path);
    }
}

std::unique_ptr<TensorView> LuaInterface::callPreprocess(ImageView* input) {
    if (!ctx_) return nullptr;
    return ctx_->run_preprocess(input);
}

int LuaInterface::callPostprocess(TensorView* tensor, ResultBuilder* builder) {
    if (!ctx_) return -1;
    return ctx_->run_postprocess(tensor, builder);
}

const std::string& LuaInterface::getLastError() const {
    return ctx_->get_last_error();
}

void LuaInterface::clearError() {
    ctx_->clear_error();
}

void LuaInterface::collectGarbage() {
    if (ctx_) {
        ctx_->collect_garbage();
    }
}
