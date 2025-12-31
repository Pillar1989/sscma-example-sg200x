# SSCMA-Node Lua Binding 设计文档

## 1. 概述

本文档描述 SSCMA-Node 项目中 Lua Binding 的重新设计方案，基于 `lua-intf` 库实现 C++ 与 Lua 的交互，支持单模型和多模型（串行/并行独立/并行同步）运行模式。

### 1.1 设计目标

- **双脚本模式**：每个模型需要两个脚本（preprocess.lua 和 post.lua）
- **上下文隔离**：每个模型有独立的 LuaContext，防止脚本互相干扰
- **充分利用 lua-intf**：使用 lua-intf 的 LuaBinding API 导出模块
- **三模式支持**：串行/并行独立/并行同步

### 1.2 使用模式

#### 单模型（命令行模式）

```bash
./sscma-model-lua preprocess.lua model.cvimodel post.lua input.jpg output.jpg
```

#### 多模型（JSON 配置模式）

```json
{
  "mode": "parallel",
  "parallel_mode": "independent",
  "models": [
    {
      "id": "face_detect",
      "name": "face-detection",
      "uri": "/userdata/Models/face_det.smodel",
      "algorithm": 1,
      "preprocess_lua": "face_preprocess.lua",
      "post_lua": "yolov8_detection.lua",
      "websocket": true
    },
    {
      "id": "body_pose",
      "name": "body-pose",
      "uri": "/userdata/Models/pose.smodel",
      "algorithm": 4,
      "preprocess_lua": "pose_preprocess.lua",
      "post_lua": "yolov8_pose.lua",
      "websocket": true
    }
  ]
}
```

---

## 2. 整体架构

```
┌─────────────────────────────────────────────────────────────────────────────┐
│                         SSCMA-Node Lua Binding 架构                          │
├─────────────────────────────────────────────────────────────────────────────┤
│                                                                              │
│  ┌─────────────────────────────────────────────────────────────────────┐    │
│  │                         ModelManager                                 │    │
│  │  - 多模型生命周期管理                                                 │    │
│  │  - 支持串行/并行独立/并行同步模式                                      │    │
│  │  - 模型间数据传递（引用计数）                                          │    │
│  └─────────────────────────────────────────────────────────────────────┘    │
│                                    │                                         │
│  ┌─────────────────────────────────────────────────────────────────────┐    │
│  │                      ModelInstance (每个模型)                         │    │
│  │                                                                     │    │
│  │  ┌───────────────────────────────────────────────────────────────┐ │    │
│  │  │                     LuaContext (独立 VM)                       │ │    │
│  │  │  ┌─────────────────┐  ┌─────────────────────────────────────┐ │ │    │
│  │  │  │ preprocess_lua  │  │ post_lua                           │ │ │    │
│  │  │  │                 │  │                                     │ │ │    │
│  │  │  │ function run()  │  │ function run(tensor, builder)       │ │ │    │
│  │  │  │     -- 前处理    │  │     -- 后处理                       │ │ │    │
│  │  │  │ end             │  │ end                                 │ │ │    │
│  │  │  └─────────────────┘  └─────────────────────────────────────┘ │ │    │
│  │  │                                                             │ │    │
│  │  │  ┌─────────────────────────────────────────────────────────┐ │ │    │
│  │  │  │              lua-intf 绑定层                              │ │ │    │
│  │  │  │  - Module "img" (图像操作)                                │ │ │    │
│  │  │  │  - Module "sscma" (Native Ops)                           │ │ │    │
│  │  │  │  - Class "TensorView"                                    │ │ │    │
│  │  │  │  - Class "ResultBuilder"                                 │ │ │    │
│  │  │  │  - Module "log" (日志)                                   │ │ │    │
│  │  │  └─────────────────────────────────────────────────────────┘ │ │    │
│  │  └───────────────────────────────────────────────────────────────┘ │    │
│  └─────────────────────────────────────────────────────────────────────┘    │
│                                                                              │
│  ┌─────────────────────────────────────────────────────────────────────┐    │
│  │                      C++ Native Ops Library                          │    │
│  │                                                                     │    │
│  │  ┌──────────────┐  ┌──────────────┐  ┌──────────────────────────┐  │    │
│  │  │ Image Ops    │  │ Math Ops     │  │ ML Ops                   │  │    │
│  │  │              │  │              │  │                          │  │    │
│  │  │ - resize     │  │ - sigmoid    │  │  - decode_boxes          │  │    │
│  │  │ - crop       │  │ - softmax    │  │  - nms                   │  │    │
│  │  │ - convert    │  │ - scale      │  │  - decode_keypoints      │  │    │
│  │  │ - normalize  │  │ - dequantize │  │  - argmax                │  │    │
│  │  │ - to_tensor  │  │              │  │  - top_k                 │  │    │
│  │  └──────────────┘  └──────────────┘  └──────────────────────────┘  │    │
│  └─────────────────────────────────────────────────────────────────────┘    │
│                                                                              │
└─────────────────────────────────────────────────────────────────────────────┘
```

---

## 3. 核心数据结构

### 3.1 ImageData

**文件**: `components/lua-binding/include/lua_interface.h`

```cpp
struct ImageData {
    void* data;
    int width;
    int height;
    int channels;
    int format;
};
```

### 3.2 Tensor

**文件**: `components/lua-binding/include/lua_interface.h`

```cpp
struct Tensor {
    void* data;
    int width;
    int height;
    int channels;
    const char* dtype;
};
```

### 3.3 InferenceResult

**文件**: `components/lua-binding/include/lua_interface.h`

```cpp
struct InferenceResult {
    int model_id;
    int tensor_count;
    int input_width;
    int input_height;
    const char* json_output;
    
    void init() {
        model_id = 0;
        tensor_count = 0;
        input_width = 0;
        input_height = 0;
        json_output = nullptr;
    }
};
```

### 3.4 BBoxArray

**文件**: `components/lua-binding/include/native_ops.h`

```cpp
struct BBox {
    float x1, y1, x2, y2;
    float score;
    int class_id;
    
    float x() const { return (x1 + x2) / 2; }
    float y() const { return (y1 + y2) / 2; }
    float w() const { return x2 - x1; }
    float h() const { return y2 - y1; }
};

class BBoxArray {
public:
    void init(size_t capacity);
    BBox* add();
    size_t size() const { return size_; }
    BBox& operator[](size_t index) { return boxes_[index]; }
    const BBox& operator[](size_t index) const { return boxes_[index]; }
    
private:
    BBox* boxes_;
    size_t capacity_;
    size_t size_;
};
```

### 3.5 ModelConfig

**文件**: `components/lua-binding/include/model_config.h`

```cpp
struct ModelConfig {
    std::string id;
    std::string name;
    std::string uri;
    int algorithm;
    std::string preprocess_lua;
    std::string post_lua;
    bool websocket;
    
    nlohmann::json to_json() const {
        return {
            {"id", id},
            {"name", name},
            {"uri", uri},
            {"algorithm", algorithm},
            {"preprocess_lua", preprocess_lua},
            {"post_lua", post_lua},
            {"websocket", websocket}
        };
    }
};
```

### 3.6 PipelineConfig

**文件**: `components/lua-binding/include/model_config.h`

```cpp
enum class RunMode {
    SERIAL,
    PARALLEL_INDEPENDENT,
    PARALLEL_SYNC
};

struct PipelineConfig {
    RunMode mode = RunMode::SERIAL;
    std::vector<ModelConfig> models;
    
    nlohmann::json to_json() const {
        nlohmann::json j;
        j["mode"] = static_cast<int>(mode);
        j["models"] = nlohmann::json::array();
        for (const auto& model : models) {
            j["models"].push_back(model.to_json());
        }
        return j;
    }
};
```

### 3.7 ModelResult

**文件**: `components/lua-binding/include/model_config.h`

```cpp
struct ModelResult {
    std::string model_id;
    bool success = false;
    int result_count = 0;
    std::string json_output;
    uint64_t preprocess_time_ms = 0;
    uint64_t postprocess_time_ms = 0;
};
```

### 3.8 PipelineResult

**文件**: `components/lua-binding/include/model_config.h`

```cpp
struct PipelineResult {
    std::vector<ModelResult> results;
    uint64_t total_time_ms = 0;
    bool success = true;
    
    std::string to_json() const {
        nlohmann::json j;
        j["success"] = success;
        j["total_time_ms"] = total_time_ms;
        j["results"] = nlohmann::json::array();
        for (const auto& r : results) {
            nlohmann::json jr;
            jr["model_id"] = r.model_id;
            jr["success"] = r.success;
            jr["result_count"] = r.result_count;
            jr["output"] = nlohmann::json::parse(r.json_output);
            jr["preprocess_time_ms"] = r.preprocess_time_ms;
            jr["postprocess_time_ms"] = r.postprocess_time_ms;
            j["results"].push_back(jr);
        }
        return j.dump();
    }
};
```

---

## 4. 脚本接口规范

### 4.1 预处理脚本

**文件**: `<model>_preprocess.lua`

```lua
function run(input_image)
    -- input_image: ImageData 对象
    -- 返回: TensorView 对象
    
    local tensor = img.to_tensor(input_image)
    tensor = img.resize(tensor, 640, 640)
    tensor = img.convert(tensor, "RGB")
    tensor = img.normalize(tensor, 0.5, 0.5)
    return tensor
end

function get_config()
    return {
        name = "example_preprocess",
        version = "1.0",
        author = "SSCMA"
    }
end
```

### 4.2 后处理脚本

**文件**: `<model>_post.lua`

```lua
function run(tensor, result_builder)
    -- tensor: TensorView 对象 (模型输出)
    -- result_builder: ResultBuilder 对象
    
    binding.log("Processing inference result")
    
    local boxes = sscma.decode_yolo(tensor, 80, 0.5)
    boxes = sscma.nms(boxes, 0.5)
    
    for _, box in ipairs(boxes) do
        result_builder:add_box(box.x, box.y, box.w, box.h, box.score, box.class_id)
    end
    
    return result_builder:to_json()
end

function get_config()
    return {
        name = "example_postprocess",
        version = "1.0",
        author = "SSCMA"
    }
end
```

### 4.3 Lua API 参考

#### img 模块 (图像操作)

```lua
-- 创建图像视图
local image = img.load(path)           -- 从文件加载
local image = img.create(w, h, fmt)    -- 创建空白图像

-- 图像变换
local resized = image:resize(w, h)                    -- 调整尺寸
local cropped = image:crop(x, y, w, h)                -- 裁剪
local converted = image:convert(fmt)                  -- 颜色空间转换 (BGR/RGB/HSV)
local normalized = image:normalize(mean, std)         -- 归一化

-- 转换为张量
local tensor = image:to_tensor()
```

#### sscma 模块 (Native Ops)

```lua
-- 数学运算
local scaled = sscma.scale(tensor, scale)
local dest = sscma.sigmoid(tensor)
local normalized = sscma.softmax(tensor)

-- 后处理
local boxes = sscma.decode_yolo(tensor, num_classes, score_threshold)
local boxes = sscma.decode_keypoints(tensor, num_poses, num_kpts)
local kept = sscma.nms(boxes, iou_threshold)
local ious = sscma.iou(boxes1, boxes2)
local scores = sscma.argmax(tensor, axis)
local topk = sscma.top_k(tensor, k)
```

#### result_builder 模块 (结果构建)

```lua
-- 添加检测结果
result_builder:add_box(x, y, w, h, score, class_id)
result_builder:add_keypoints(keypoints, score, class_id)
result_builder:add_mask(mask, x, y, w, h)

-- 获取结果
local json = result_builder:to_json()
```

#### binding 模块 (日志)

```lua
binding.log("message")
binding.warn("warning")
binding.error("error")
```

---

## 5. lua-intf 绑定实现

### 5.1 LuaBinding

**文件**: `components/lua-binding/include/lua_binding.h`

```cpp
class LuaBinding {
public:
    static LuaBinding& Instance() {
        static LuaBinding instance;
        return instance;
    }
    
    void registerModule(LuaIntf::LuaContext& lua);
    
private:
    LuaBinding() = default;
    void registerImgModule(LuaIntf::LuaContext& lua);
    void registerSscmaModule(LuaIntf::LuaContext& lua);
    void registerBindingModule(LuaIntf::LuaContext& lua);
    void registerClasses(LuaIntf::LuaContext& lua);
};
```

### 5.2 注册 ImageView 类

```cpp
void LuaBinding::registerClasses(LuaIntf::LuaContext& lua) {
    lua.registerClass<ImageView>(
        "ImageView",
        "new", std::function<ImageView*(const ImageData&)>(
            [](const ImageData& data) {
                return new ImageView(data.data, data.width, data.height, 
                                    data.channels, static_cast<ImageFormat>(data.format));
            }
        ),
        "width", &ImageView::width,
        "height", &ImageView::height,
        "channels", &ImageView::channels,
        "resize", &ImageView::resize,
        "resize_letterbox", &ImageView::resize_letterbox,
        "crop", &ImageView::crop,
        "convert", &ImageView::convert,
        "normalize", &ImageView::normalize,
        "to_tensor", &ImageView::to_tensor
    );
}
```

### 5.3 注册 Native Ops 模块

```cpp
void LuaBinding::registerSscmaModule(LuaIntf::LuaContext& lua) {
    lua.module("sscma", [](LuaIntf::LuaModule& m) {
        m.addFunction("scale", [](TensorView* tensor, float scale) {
            NativeOps::Instance().scale(tensor->data(), tensor->size(), scale);
        });
        
        m.addFunction("sigmoid", [](TensorView* tensor) {
            NativeOps::Instance().sigmoid(tensor->data(), tensor->size());
        });
        
        m.addFunction("softmax", [](TensorView* tensor, int axis) {
            NativeOps::Instance().softmax(tensor->data(), tensor->shape(), tensor->ndim(), axis);
        });
        
        m.addFunction("nms", [](BBoxArray& boxes, float iou_threshold) {
            std::vector<int> kept;
            NativeOps::Instance().nms(&boxes, kept, iou_threshold);
            return kept;
        });
        
        m.addFunction("iou", [](const BBoxArray& a, const BBoxArray& b) {
            return NativeOps::Instance().iou(a, b);
        });
        
        m.addFunction("decode_yolo", &NativeOps::Instance().decode_yolo);
        m.addFunction("decode_keypoints", &NativeOps::Instance().decode_keypoints);
        m.addFunction("argmax_2d", &NativeOps::Instance().argmax_2d);
        m.addFunction("top_k", &NativeOps::Instance().top_k);
    });
}
```

### 5.4 注册 ResultBuilder 类

```cpp
void LuaBinding::registerClasses(LuaIntf::LuaContext& lua) {
    lua.registerClass<ResultBuilder>(
        "ResultBuilder",
        "new", []() { return new ResultBuilder(); },
        "add_box", &ResultBuilder::add_box,
        "add_keypoint", &ResultBuilder::add_keypoint,
        "add_mask", &ResultBuilder::add_mask,
        "to_json", &ResultBuilder::to_json,
        "clear", &ResultBuilder::clear
    );
}
```

---

## 6. 脚本上下文管理

### 6.1 ScriptContext 设计

**文件**: `components/lua-binding/include/script_context.h`

```cpp
class ScriptContext {
public:
    explicit ScriptContext(size_t memory_limit = 4 * 1024 * 1024);
    ~ScriptContext();
    
    bool loadPreprocessScript(const std::string& path);
    bool loadPostScript(const std::string& path);
    
    std::unique_ptr<TensorView> runPreprocess(const ImageData& input);
    int runPostprocess(TensorView* tensor, ResultBuilder* builder);
    
    const std::string& getLastError() const { return last_error_; }
    void setMemoryLimit(size_t bytes);
    
    ScriptContext(const&) = delete;
    ScriptContext& operator=(const&) = delete;

private:
    bool executeFunction(const char* func_name, int nargs, int nresults);
    
    LuaIntf::LuaContext lua_;
    std::string preprocess_path_;
    std::string post_path_;
    std::string last_error_;
    bool preprocess_loaded_ = false;
    bool post_loaded_ = false;
};
```

### 6.2 脚本加载实现

**文件**: `components/lua-binding/src/script_context.cpp`

```cpp
bool ScriptContext::loadPreprocessScript(const std::string& path) {
    if (!lua_.loadFile(path.c_str())) {
        last_error_ = "Failed to load preprocess script: " + lua_.getLastError();
        return false;
    }
    
    lua_.pcall(0, 0);
    
    if (!lua_.globals()["run"] || !lua_.globals()["run"].isFunction()) {
        last_error_ = "preprocess.lua must define run(input_image) function";
        return false;
    }
    
    preprocess_path_ = path;
    preprocess_loaded_ = true;
    return true;
}

bool ScriptContext::loadPostScript(const std::string& path) {
    if (!lua_.loadFile(path.c_str())) {
        last_error_ = "Failed to load post script: " + lua_.getLastError();
        return false;
    }
    
    lua_.pcall(0, 0);
    
    if (!lua_.globals()["run"] || !lua_.globals()["run"].isFunction()) {
        last_error_ = "post.lua must define run(tensor, builder) function";
        return false;
    }
    
    post_path_ = path;
    post_loaded_ = true;
    return true;
}
```

### 6.3 预处理执行

```cpp
std::unique_ptr<TensorView> ScriptContext::runPreprocess(const ImageData& input) {
    lua_.pushFunction("run");
    
    LuaIntf::LuaRef image_data = LuaIntf::LuaRef::createTable(lua_.state());
    image_data["data"] = input.data;
    image_data["width"] = input.width;
    image_data["height"] = input.height;
    image_data["channels"] = input.channels;
    image_data["format"] = input.format;
    
    image_data.push();
    
    if (!lua_.pcall(1, 1)) {
        last_error_ = "Preprocess error: " + lua_.getLastError();
        return nullptr;
    }
    
    LuaIntf::LuaRef result(lua_.state(), -1);
    
    if (!result.isUserdata()) {
        last_error_ = "Preprocess must return TensorView";
        return nullptr;
    }
    
    auto* tensor = result.toUserdata<TensorView>();
    lua_.pop(1);
    
    return std::unique_ptr<TensorView>(tensor);
}
```

### 6.4 后处理执行

```cpp
int ScriptContext::runPostprocess(TensorView* tensor, ResultBuilder* builder) {
    lua_.pushFunction("run");
    
    tensor->pushToLua(lua_.state());
    builder->pushToLua(lua_.state());
    
    if (!lua_.pcall(2, 1)) {
        last_error_ = "Postprocess error: " + lua_.getLastError();
        return -1;
    }
    
    lua_.pop(1);
    lua_.gc(LUA_GCCOLLECT);
    
    return builder->size();
}
```

**设计特点**:
- 每个模型实例拥有独立的 ScriptContext
- 独立的 Lua VM，确保脚本隔离
- 支持独立的预处理和后处理脚本

---

## 7. 多模型支持

### 7.1 ModelInstance

**文件**: `components/lua-binding/include/model_instance.h`

```cpp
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
```

### 7.2 ModelPipeline

**文件**: `components/lua-binding/include/model_pipeline.h`

```cpp
class ModelPipeline {
public:
    bool initialize(const PipelineConfig& config);
    void shutdown();
    
    PipelineResult run(const ImageData& input);
    RunMode get_mode() const { return config_.mode; }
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
```

### 7.3 三种运行模式

#### 串行模式 (SERIAL)

```cpp
PipelineResult ModelPipeline::run_serial(const ImageData& input) {
    PipelineResult result;
    
    std::unique_ptr<ImageView> current_image = std::make_unique<ImageView>(
        input.data, input.width, input.height, input.channels, 
        static_cast<ImageFormat>(input.format));
    
    for (size_t i = 0; i < models_.size(); ++i) {
        ModelResult model_result;
        model_result.model_id = models_[i]->get_id();
        
        if (models_[i]) {
            auto tensor = models_[i]->run_preprocess(current_image.get());
            ResultBuilder builder;
            int count = models_[i]->run_postprocess(tensor.get(), &builder);
            
            model_result.success = (count >= 0);
            model_result.result_count = count;
            model_result.json_output = builder.to_json();
        }
        
        result.results.push_back(model_result);
    }
    
    return result;
}
```

#### 并行独立模式 (PARALLEL_INDEPENDENT)

```cpp
PipelineResult ModelPipeline::run_parallel_independent(const ImageData& input) {
    PipelineResult result;
    
    std::vector<std::future<ModelResult>> futures;
    futures.reserve(models_.size());
    
    for (size_t i = 0; i < models_.size(); ++i) {
        auto future = std::async(std::launch::async, [this, i, &input]() {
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
            
            return model_result;
        });
        futures.push_back(std::move(future));
    }
    
    for (auto& future : futures) {
        result.results.push_back(future.get());
    }
    
    return result;
}
```

#### 并行同步模式 (PARALLEL_SYNC)

```cpp
PipelineResult ModelPipeline::run_parallel_sync(const ImageData& input) {
    PipelineResult result;
    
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
            
            sync_barrier.arrive_and_wait();
            
            return model_result;
        });
        futures.push_back(std::move(future));
    }
    
    for (auto& future : futures) {
        result.results.push_back(future.get());
    }
    
    return result;
}
```

---

## 8. 测试设计

### 8.1 测试理念

本项目采用 **CLI 功能测试** 而非单元测试（gtest）。每个测试是一个独立的 CLI 程序，直接验证完整的预处理→模型推理→后处理流程。这种测试方式的优势在于：

**端到端验证**：测试覆盖从输入图像到最终结果的完整链路，确保各组件协同工作正常。传统的单元测试虽然能够验证单个函数的正确性，但无法模拟真实的运行场景，容易遗漏组件间的集成问题。通过 CLI 功能测试，我们可以在开发过程中尽早发现接口不匹配、数据格式错误等问题。

**真实场景模拟**：使用实际的 Lua 脚本和模型文件进行测试，测试环境与生产环境高度一致。测试脚本可以直接复用为使用示例，降低学习和使用成本。测试过程中使用的参数配置、文件路径等都与实际部署时保持一致，确保测试结果的可靠性。

**简单直观**：测试命令即使用示例，新手可以快速理解如何使用系统。命令格式遵循 Unix 哲学，参数简洁、支持组合、易于集成到 CI/CD 流程中。测试输出清晰明了，通过与否一目了然。

**易于调试**：失败时可以直接观察中间结果，定位问题所在。测试程序支持详细输出模式（`--verbose`），可以打印每个步骤的执行情况。测试脚本中的 `binding.log()` 函数可以在运行时输出调试信息。

### 8.2 测试目录结构

```
solutions/sscma-model-lua/
└── tests/
    ├── CMakeLists.txt              # 测试构建配置（包含所有子目录）
    │
    ├── basic/                      # 基础功能测试
    │   ├── CMakeLists.txt         # 基础测试构建配置
    │   ├── test_basic.cpp         # 主测试程序
    │   ├── preprocess.lua         # 示例预处理脚本
    │   └── post.lua               # 示例后处理脚本
    │
    ├── script_context/            # ScriptContext 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_vm_init.cpp       # VM 初始化测试
    │   ├── test_vm_isolation.cpp  # VM 隔离性测试
    │   ├── test_script_load.cpp   # 脚本加载测试
    │   └── scripts/               # 测试用 Lua 脚本
    │       └── isolated_env.lua
    │
    ├── image_view/                # ImageView 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_image_resize.cpp  # 图像缩放测试
    │   ├── test_image_convert.cpp # 颜色空间转换测试
    │   ├── test_image_normalize.cpp # 归一化测试
    │   ├── test_image_to_tensor.cpp # 转张量测试
    │   └── scripts/               # 测试用 Lua 脚本
    │       └── preprocess.lua
    │
    ├── tensor_view/               # TensorView 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_tensor_shape.cpp  # 形状查询测试
    │   ├── test_tensor_dtype.cpp  # 数据类型测试
    │   └── scripts/               # 测试用 Lua 脚本
    │       └── preprocess.lua
    │
    ├── result_builder/            # ResultBuilder 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_result_boxes.cpp  # 边界框构建测试
    │   ├── test_result_json.cpp   # JSON 序列化测试
    │   └── scripts/
    │       └── post.lua
    │
    ├── native_ops/                # NativeOps 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_sigmoid.cpp       # Sigmoid 函数测试
    │   ├── test_softmax.cpp       # Softmax 函数测试
    │   ├── test_nms.cpp           # NMS 算法测试
    │   ├── test_iou.cpp           # IOU 计算测试
    │   ├── test_decode_boxes.cpp  # 边界框解码测试
    │   └── scripts/
    │       └── post.lua
    │
    ├── model_instance/            # ModelInstance 功能测试
    │   ├── CMakeLists.txt
    │   ├── test_instance_init.cpp  # 实例初始化测试
    │   ├── test_preprocess.cpp     # 预处理执行测试
    │   ├── test_postprocess.cpp    # 后处理执行测试
    │   └── scripts/
    │       ├── preprocess.lua
    │       └── post.lua
    │
    ├── serial/                    # 串行模式测试
    │   ├── CMakeLists.txt
    │   ├── test_serial.cpp        # 串行执行测试
    │   └── scripts/               # 测试用 Lua 脚本
    │       ├── model1_preprocess.lua
    │       ├── model1_post.lua
    │       ├── model2_preprocess.lua
    │       └── model2_post.lua
    │
    ├── parallel_independent/      # 并行独立模式测试
    │   ├── CMakeLists.txt
    │   ├── test_parallel_ind.cpp  # 并行独立执行测试
    │   └── scripts/
    │       ├── model1_preprocess.lua
    │       ├── model1_post.lua
    │       ├── model2_preprocess.lua
    │       └── model2_post.lua
    │
    └── parallel_sync/             # 并行同步模式测试
        ├── CMakeLists.txt
        ├── test_parallel_sync.cpp # 并行同步执行测试
        └── scripts/
            ├── model1_preprocess.lua
            ├── model1_post.lua
            ├── model2_preprocess.lua
            └── model2_post.lua
```

### 8.3 测试用例详细说明

#### 8.3.1 基础功能测试（basic）

**测试目标**：验证 LuaInterface 的基本功能，包括预处理脚本加载、执行，后处理脚本加载、执行。

**测试命令**：
```bash
test_basic PREPROC.lua POST.lua [OPTIONS]
```

**参数说明**：
| 参数 | 说明 | 默认值 | 是否必填 |
|------|------|--------|----------|
| `PREPROC.lua` | 预处理脚本路径 | 无 | 是 |
| `POST.lua` | 后处理脚本路径 | 无 | 是 |
| `--model PATH` | 模型文件路径 | `model.cvimodel` | 否 |
| `--input PATH` | 输入文件路径 | `input.jpg` | 否 |
| `--output PATH` | 输出文件路径 | `output.jpg` | 否 |
| `--verbose, -v` | 详细输出模式 | 关闭 | 否 |
| `--help, -h` | 显示帮助信息 | 无 | 否 |

**使用示例**：
```bash
# 最简形式（使用默认路径）
cd tests/basic
./test_basic preprocess.lua post.lua

# 指定模型和输入
./test_basic preprocess.lua post.lua --model yolo.cvimodel --input test.jpg

# 详细输出模式
./test_basic preprocess.lua post.lua --verbose

# 指定所有参数
./test_basic preprocess.lua post.lua --model yolo.cvimodel --input test.jpg --output result.json
```

**测试流程**：
```
1. 初始化 LuaInterface
   ├─ 创建 Lua VM
   └─ 设置默认路径

2. 加载预处理脚本
   ├─ 读取脚本文件
   ├─ 编译为字节码
   └─ 缓存到注册表

3. 创建测试输入数据
   ├─ 分配内存
   ├─ 设置尺寸（640x480x3）
   └─ 填充测试数据

4. 执行预处理
   ├─ 调用 Lua 函数 preprocess(input)
   ├─ 返回张量视图
   └─ 输出形状验证

5. 加载后处理脚本
   ├─ 读取脚本文件
   ├─ 编译为字节码
   └─ 缓存到注册表

6. 执行后处理
   ├─ 调用 Lua 函数 postprocess(tensor, builder)
   ├─ 构建检测结果
   └─ 输出 JSON

7. 验证结果
   ├─ 预处理返回 true
   ├─ 后处理返回 true
   └─ 输出文件生成
```

**预期输出**：
```
=== Lua Binding Functional Test ===
Preprocess script: preprocess.lua
Postprocess script: post.lua
Model: model.cvimodel
Input: input.jpg
Output: output.jpg
[OK] Lua VM initialized
Test: Load preprocess script...
Test: Execute preprocess...
[OK] Preprocess completed, output shape: 3x640x640
Test: Load postprocess script...
Test: Execute postprocess...
=== Test PASSED ===
```

**失败场景**：
```
Test: Load preprocess script...
ERROR: Failed to load preprocess script: syntax error near 'end'
=== Test FAILED ===

Test: Execute preprocess...
ERROR: Preprocess function returned false
=== Test FAILED ===
```

#### 8.3.2 ScriptContext 功能测试（script_context）

**测试目标**：验证 ScriptContext 的核心功能，包括 VM 初始化、脚本加载、环境隔离。

**测试用例**：

**VM 初始化测试（test_vm_init.cpp）**：
```bash
test_vm_init
```
测试 ScriptContext 能否正确初始化 Lua VM，验证 VM 状态、内存限制、库加载。

**VM 隔离性测试（test_vm_isolation.cpp）**：
```bash
test_vm_isolation
```
测试不同 ScriptContext 之间的变量隔离，验证全局变量不会互相影响。

**脚本加载测试（test_script_load.cpp）**：
```bash
test_script_load SCRIPT.lua
```
测试脚本加载功能，包括语法检查、字节码编译、缓存机制。

#### 8.3.3 ImageView 功能测试（image_view）

**测试目标**：验证图像处理功能，包括缩放、颜色转换、归一化、转张量。

**测试用例**：

**图像缩放测试（test_image_resize.cpp）**：
```bash
test_image_resize INPUT.jpg WIDTH HEIGHT [--verbose]
```
测试 `img.resize()` 函数，验证输出尺寸正确、像素正确插值。

**颜色空间转换测试（test_image_convert.cpp）**：
```bash
test_image_convert INPUT.jpg [--verbose]
```
测试 `img.convert()` 函数，验证 BGR↔RGB↔HSV 转换正确。

**归一化测试（test_image_normalize.cpp）**：
```bash
test_image_normalize INPUT.jpg [--verbose]
```
测试 `img.normalize()` 函数，验证归一化公式正确、输出范围正确。

**转张量测试（test_image_to_tensor.cpp）**：
```bash
test_image_to_tensor INPUT.jpg [--verbose]
```
测试 `img.to_tensor()` 函数，验证张量形状正确、数据连续。

**链式操作测试**：
```bash
test_image_chain INPUT.jpg --verbose
```
测试图像操作链式调用：
```lua
local tensor = image:resize(640, 640)
                    :convert("RGB")
                    :normalize(0.5, 0.5)
                    :to_tensor()
```

#### 8.3.4 TensorView 功能测试（tensor_view）

**测试目标**：验证张量视图功能，包括形状查询、数据类型、内存访问。

**测试用例**：

**形状查询测试（test_tensor_shape.cpp）**：
```bash
test_tensor_shape
```
测试 `tensor:shape()` 返回正确的维度信息。

**数据类型测试（test_tensor_dtype.cpp）**：
```bash
test_tensor_dtype
```
测试 `tensor:dtype()` 返回正确的数据类型（fp32、int8、uint8 等）。

#### 8.3.5 ResultBuilder 功能测试（result_builder）

**测试目标**：验证结果构建器功能，包括边界框添加、关键点添加、JSON 序列化。

**测试用例**：

**边界框构建测试（test_result_boxes.cpp）**：
```bash
test_result_boxes
```
测试 `result_builder:add_box()` 添加边界框，验证坐标转换、置信度处理。

**JSON 序列化测试（test_result_json.cpp）**：
```bash
test_result_json
```
测试 `result_builder:to_json()` 序列化结果，验证 JSON 格式正确、内容完整。

#### 8.3.6 NativeOps 功能测试（native_ops）

**测试目标**：验证原生操作功能，包括数学函数、NMS、IOU、边界框解码。

**测试用例**：

**Sigmoid 函数测试（test_sigmoid.cpp）**：
```bash
test_sigmoid
```
测试 `sscma.sigmoid()` 函数，验证输出范围（0，1）、数值精度。

**Softmax 函数测试（test_softmax.cpp）**：
```bash
test_softmax
```
测试 `sscma.softmax()` 函数，验证输出和为 1、数值稳定性。

**NMS 算法测试（test_nms.cpp）**：
```bash
test_nms
```
测试 `sscma.nms()` 函数，验证重叠抑制正确、返回结果正确排序。

**IOU 计算测试（test_iou.cpp）**：
```bash
test_iou
```
测试 `sscma.iou()` 函数，验证交并比计算正确、边界情况处理。

**边界框解码测试（test_decode_boxes.cpp）**：
```bash
test_decode_boxes
```
测试 `sscma.decode_yolo()` 函数，验证坐标变换、置信度阈值。

#### 8.3.7 ModelInstance 功能测试（model_instance）

**测试目标**：验证模型实例功能，包括初始化、预处理执行、后处理执行。

**测试用例**：

**实例初始化测试（test_instance_init.cpp）**：
```bash
test_instance_init MODEL.cvimodel PREPROC.lua POST.lua
```
测试 ModelInstance 能否正确加载模型和脚本。

**预处理执行测试（test_preprocess.cpp）**：
```bash
test_preprocess MODEL.cvimodel PREPROC.lua INPUT.jpg
```
测试预处理执行流程，验证输出张量形状正确。

**后处理执行测试（test_postprocess.cpp）**：
```bash
test_postprocess MODEL.cvimodel POST.lua TENSOR_FILE
```
测试后处理执行流程，验证结果构建正确。

#### 8.3.8 串行模式测试（serial）

**测试目标**：验证多模型串行执行模式，按顺序执行各模型。

**测试命令**：
```bash
test_serial MODEL1_PREPROC.lua MODEL1_POST.lua MODEL2_PREPROC.lua MODEL2_POST.lua [OPTIONS]
```

**参数说明**：
| 参数 | 说明 | 默认值 |
|------|------|--------|
| `MODEL1_PREPROC.lua` | 模型1预处理脚本 | 必填 |
| `MODEL1_POST.lua` | 模型1后处理脚本 | 必填 |
| `MODEL2_PREPROC.lua` | 模型2预处理脚本 | 必填 |
| `MODEL2_POST.lua` | 模型2后处理脚本 | 必填 |
| `--input PATH` | 输入文件路径 | `input.jpg` |
| `--output PATH` | 输出路径 | `output.json` |
| `--verbose, -v` | 详细输出 | 关闭 |

**使用示例**：
```bash
./test_serial \
    model1_preprocess.lua model1_post.lua \
    model2_preprocess.lua model2_post.lua \
    --input test.jpg --output result.json

# 详细输出
./test_serial \
    model1_preprocess.lua model1_post.lua \
    model2_preprocess.lua model2_post.lua \
    --input test.jpg --verbose
```

**测试流程**：
```
1. 创建 ModelPipeline，设置为 SERIAL 模式
2. 加载两个模型的配置和脚本
3. 执行流水线
   ├─ 模型1预处理：输入图像 → 预处理 → 张量
   ├─ 模型1后处理：张量 → 后处理 → 结果1
   ├─ 模型2预处理：输入图像 → 预处理 → 张量
   └─ 模型2后处理：张量 → 后处理 → 结果2
4. 验证两个模型结果都正确
```

**预期输出**：
```
=== Serial Pipeline Test ===
Mode: SERIAL
Model count: 2
Input: test.jpg
[OK] Model1 initialized
[OK] Model2 initialized
[OK] Model1 preprocess completed
[OK] Model1 postprocess completed, results: 5
[OK] Model2 preprocess completed
[OK] Model2 postprocess completed, results: 3
=== Test PASSED ===
```

#### 8.3.9 并行独立模式测试（parallel_independent）

**测试目标**：验证多模型并行独立执行模式，各模型独立运行。

**测试命令**：
```bash
test_parallel_ind MODEL1_PREPROC.lua MODEL1_POST.lua MODEL2_PREPROC.lua MODEL2_POST.lua [OPTIONS]
```

**使用示例**：
```bash
./test_parallel_ind \
    model1_preprocess.lua model1_post.lua \
    model2_preprocess.lua model2_post.lua \
    --input test.jpg --verbose
```

**测试流程**：
```
1. 创建 ModelPipeline，设置为 PARALLEL_INDEPENDENT 模式
2. 加载两个模型的配置和脚本
3. 执行流水线（使用 std::async 并行执行）
   ├─ 任务1：模型1预处理 + 模型1后处理
   └─ 任务2：模型2预处理 + 模型2后处理
4. 等待所有任务完成
5. 验证两个模型结果都正确
```

**预期输出**：
```
=== Parallel Independent Pipeline Test ===
Mode: PARALLEL_INDEPENDENT
Model count: 2
[OK] Model1 initialized
[OK] Model2 initialized
[OK] Parallel execution started
[OK] All models completed
Model1 results: 5
Model2 results: 3
=== Test PASSED ===
```

#### 8.3.10 并行同步模式测试（parallel_sync）

**测试目标**：验证多模型并行同步执行模式，使用 barrier 同步。

**测试命令**：
```bash
test_parallel_sync MODEL1_PREPROC.lua MODEL1_POST.lua MODEL2_PREPROC.lua MODEL2_POST.lua [OPTIONS]
```

**使用示例**：
```bash
./test_parallel_sync \
    model1_preprocess.lua model1_post.lua \
    model2_preprocess.lua model2_post.lua \
    --input test.jpg --verbose
```

**测试流程**：
```
1. 创建 ModelPipeline，设置为 PARALLEL_SYNC 模式
2. 加载两个模型的配置和脚本
3. 创建 barrier（数量等于模型数）
4. 执行流水线（使用 std::async + std::barrier）
   ├─ 任务1：模型1预处理 + barrier.wait() + 模型1后处理
   └─ 任务2：模型2预处理 + barrier.wait() + 模型2后处理
5. 等待所有任务完成
6. 验证两个模型结果都正确
```

**预期输出**：
```
=== Parallel Sync Pipeline Test ===
Mode: PARALLEL_SYNC
Model count: 2
[OK] Model1 initialized
[OK] Model2 initialized
[OK] Barrier created (count: 2)
[OK] Parallel execution started
[OK] Synchronization completed
[OK] All models completed
Model1 results: 5
Model2 results: 3
=== Test PASSED ===
```

### 8.4 测试覆盖率要求

| 测试模块 | 测试类型 | 最低覆盖率 | 目标覆盖率 | 主要测试点 |
|----------|----------|-----------|-----------|------------|
| ScriptContext | 功能测试 | 80% | 90% | VM 初始化、脚本加载、环境隔离 |
| ImageView | 功能测试 | 85% | 95% | resize、convert、normalize、to_tensor |
| TensorView | 功能测试 | 85% | 95% | shape、dtype、数据访问 |
| ResultBuilder | 功能测试 | 80% | 90% | add_box、add_keypoint、to_json |
| NativeOps | 功能测试 | 90% | 95% | sigmoid、softmax、nms、iou、decode |
| ModelInstance | 功能测试 | 75% | 85% | 初始化、预处理、后处理 |
| ModelPipeline | 功能测试 | 70% | 80% | SERIAL、PARALLEL_IND、PARALLEL_SYNC |

### 8.5 运行测试

**编译所有测试**：
```bash
cd build
make test_basic test_vm_init test_vm_isolation test_script_load
make test_image_resize test_image_convert test_image_normalize test_image_to_tensor
make test_tensor_shape test_tensor_dtype
make test_result_boxes test_result_json
make test_sigmoid test_softmax test_nms test_iou test_decode_boxes
make test_instance_init test_preprocess test_postprocess
make test_serial test_parallel_ind test_parallel_sync
```

**运行单个测试**：
```bash
cd tests/basic
./test_basic preprocess.lua post.lua

cd ../script_context
./test_vm_init
./test_vm_isolation
./test_script_load isolated_env.lua

cd ../image_view
./test_image_resize test.jpg 320 240
./test_image_convert test.jpg --verbose

cd ../serial
./test_serial \
    model1_preprocess.lua model1_post.lua \
    model2_preprocess.lua model2_post.lua \
    --input test.jpg
```

**运行所有测试**：
```bash
# 使用 CMake CTest
cd build
ctest --output-on-failure

# 或手动运行
cd tests/basic && ./test_basic preprocess.lua post.lua
cd ../script_context && ./test_vm_init && ./test_vm_isolation
cd ../serial && ./test_serial ...
```

---

## 9. 文件结构

```
components/lua-binding/
├── include/
│   ├── lua_interface.h           # 主接口头文件（保留兼容）
│   ├── image_view.h              # 图像视图类
│   ├── tensor_view.h             # 张量视图类
│   ├── result_builder.h          # 结果构造器
│   ├── native_ops.h              # Native Ops 接口
│   ├── model_config.h            # 模型配置结构
│   ├── script_context.h          # 脚本上下文
│   ├── model_instance.h          # 模型实例
│   ├── model_pipeline.h          # 多模型流水线
│   └── lua_binding.h             # lua-intf 绑定注册
│
├── src/
│   ├── image_view.cpp            # 图像视图实现
│   ├── tensor_view.cpp           # 张量视图实现
│   ├── result_builder.cpp        # 结果构造器实现
│   ├── native_ops.cpp            # Native Ops 实现
│   ├── lua_binding.cpp           # lua-intf 绑定注册
│   ├── script_context.cpp        # 脚本上下文实现
│   ├── model_instance.cpp        # 模型实例实现
│   └── model_pipeline.cpp        # 流水线实现
│
├── lua/
│   ├── examples/
│   │   ├── yolo_preprocess.lua   # YOLO 前处理示例
│   │   └── yolo_post.lua         # YOLO 后处理示例
│   └── README.md                 # 模块说明
│
└── CMakeLists.txt                # 构建配置
```

---

## 10. 关键设计决策

### 10.1 为什么每个模型独立 LuaContext

- **隔离性**：防止脚本互相干扰
- **内存隔离**：每个 VM 有独立的内存管理
- **安全性**：一个脚本崩溃不影响其他模型

### 10.2 为什么 C++ 管理 TensorView 生命周期

- C++ 负责内存分配和释放
- Lua 只是借用指针，不负责释放
- 避免内存泄漏

### 10.3 为什么使用链式操作

- Lua 脚本更简洁
- 符合直觉的 API 设计
- 减少中间变量

### 10.4 为什么分离 preprocess 和 post 脚本

- 职责清晰：前处理负责图像变换，后处理负责结果解析
- 灵活性：可以复用同一个后处理脚本给不同的模型
- 可测试性：可以独立测试前处理和后处理逻辑

---

## 11. 常见问题 (FAQ)

### Q1: 如何调试 Lua 脚本？

使用 `--verbose` 参数查看详细执行过程，也可以在脚本中添加 `binding.log()` 输出调试信息。

### Q2: 预处理脚本的输入参数格式？

预处理脚本接收一个 ImageData 对象，包含 `width`、`height`、`channels` 和 `data` 字段。

### Q3: 后处理脚本如何访问模型输出？

后处理脚本通过 `tensor` 参数访问模型输出张量，使用 `sscma.decode_yolo()` 等函数解析。

### Q4: 如何添加新的 Native Ops？

在 `native_ops.h` 中声明新函数，在 `native_ops.cpp` 中实现，使用 `LuaBinding` 注册到 Lua 环境。

### Q5: 内存不足怎么办？

每个 ScriptContext 有独立的内存限制（默认 4MB），可以通过 `setMemoryLimit()` 调整。

---

## 12. 参考资料

- [lua-intf 文档](https://github.com/jonathanpoelen/lua-intf)
- [Lua 5.4 参考手册](https://www.lua.org/manual/5.4/)
- SSCMA-Node 多模型串联架构需求文档

---

*文档版本: 3.0*
*最后更新: 2024-12-31*
