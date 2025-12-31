#pragma once

#include <memory>
#include <string>
#include <cstdint>

class ImageView;
class TensorView;
class ResultBuilder;

class LuaInterface {
public:
    enum class ScriptType : uint8_t {
        PREPROCESS,
        POSTPROCESS
    };

    LuaInterface();
    ~LuaInterface();

    bool initialize();

    bool loadScript(const std::string& path);
    bool loadScript(const std::string& path, ScriptType type);

    std::unique_ptr<TensorView> callPreprocess(ImageView* input);
    int callPostprocess(TensorView* tensor, ResultBuilder* builder);

    const std::string& getLastError() const;
    void clearError();
    void collectGarbage();

private:
    std::unique_ptr<class ScriptContext> ctx_;
};
