#pragma once

#include <string>
#include <memory>
#include "LuaContext.h"

class ImageView;
class TensorView;
class ResultBuilder;

class ScriptContext {
public:
    explicit ScriptContext(size_t max_memory = 4 * 1024 * 1024);
    ~ScriptContext();

    ScriptContext(const ScriptContext&) = delete;
    ScriptContext& operator=(const ScriptContext&) = delete;

    bool load_preprocess_script(const std::string& path);
    bool load_postprocess_script(const std::string& path);

    std::unique_ptr<TensorView> run_preprocess(ImageView* image);
    int run_postprocess(TensorView* tensor, ResultBuilder* builder);

    size_t get_memory_usage();
    void collect_garbage();

    const std::string& get_last_error() const { return last_error_; }
    void clear_error() { last_error_.clear(); }

private:
    bool load_script(const std::string& path, int config_idx);
    LuaIntf::LuaContext ctx_;
    std::string preprocess_path_;
    std::string post_path_;
    std::string last_error_;
    bool preprocess_loaded_ = false;
    bool post_loaded_ = false;
};
