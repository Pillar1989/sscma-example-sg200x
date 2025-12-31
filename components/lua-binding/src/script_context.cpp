#include "script_context.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"
#include "native_ops.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include "LuaIntf.h"

int luaopen_img(lua_State* L);
int luaopen_sscma(lua_State* L);

ScriptContext::ScriptContext(size_t max_memory)
    : ctx_(true)
{
    luaopen_img(ctx_.state());
    luaopen_sscma(ctx_.state());
    
    LuaIntf::LuaRef globals = LuaIntf::LuaRef::globals(ctx_.state());
    globals.set("ImageView", LuaIntf::LuaRef::createTable(ctx_.state()));
    globals.set("TensorView", LuaIntf::LuaRef::createTable(ctx_.state()));
    globals.set("ResultBuilder", LuaIntf::LuaRef::createTable(ctx_.state()));
    globals.set("BBoxArray", LuaIntf::LuaRef::createTable(ctx_.state()));
    globals.set("KeypointArray", LuaIntf::LuaRef::createTable(ctx_.state()));
}

ScriptContext::~ScriptContext() = default;

bool ScriptContext::load_script(const std::string& path, int config_idx) {
    clear_error();

    std::ifstream file(path);
    if (!file.is_open()) {
        last_error_ = "Failed to open file: " + path;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string code = buffer.str();

    try {
        ctx_.doString(code.c_str());
    } catch (const LuaIntf::LuaException& e) {
        last_error_ = e.what();
        return false;
    }

    return true;
}

bool ScriptContext::load_preprocess_script(const std::string& path) {
    if (!load_script(path, 0)) {
        return false;
    }

    try {
        LuaIntf::LuaRef run = ctx_.getGlobal("run");
        if (!run.isFunction()) {
            last_error_ = "No 'run' function found in script";
            return false;
        }
        preprocess_loaded_ = true;
        preprocess_path_ = path;
        return true;
    } catch (const LuaIntf::LuaException& e) {
        last_error_ = e.what();
        return false;
    }
}

bool ScriptContext::load_postprocess_script(const std::string& path) {
    if (!load_script(path, 1)) {
        return false;
    }

    try {
        LuaIntf::LuaRef run = ctx_.getGlobal("run");
        if (!run.isFunction()) {
            last_error_ = "No 'run' function found in script";
            return false;
        }
        post_loaded_ = true;
        post_path_ = path;
        return true;
    } catch (const LuaIntf::LuaException& e) {
        last_error_ = e.what();
        return false;
    }
}

std::unique_ptr<TensorView> ScriptContext::run_preprocess(ImageView* image) {
    if (!preprocess_loaded_) {
        last_error_ = "Preprocess script not loaded";
        return nullptr;
    }

    clear_error();

    try {
        LuaIntf::LuaRef run = ctx_.getGlobal("run");
        LuaIntf::LuaRef imgRef = LuaIntf::LuaRef::fromValue(ctx_.state(), image);
        std::tuple<LuaIntf::LuaRef> results = run.call<std::tuple<LuaIntf::LuaRef>>(imgRef);
        LuaIntf::LuaRef result = std::get<0>(results);
        void* ptr = result.toPtr();
        return std::unique_ptr<TensorView>(static_cast<TensorView*>(ptr));
    } catch (const LuaIntf::LuaException& e) {
        last_error_ = e.what();
        return nullptr;
    }
}

int ScriptContext::run_postprocess(TensorView* tensor, ResultBuilder* builder) {
    if (!post_loaded_) {
        last_error_ = "Postprocess script not loaded";
        return -1;
    }

    clear_error();

    try {
        lua_State* L = ctx_.state();
        LuaIntf::LuaRef run = ctx_.getGlobal("run");
        LuaIntf::LuaRef tensorRef = LuaIntf::LuaRef::fromValue(L, tensor);
        
        ResultBuilderPtr builderPtr(builder, [](ResultBuilder*) {});
        LuaIntf::Lua::push(L, builderPtr);
        LuaIntf::LuaRef builderRef = LuaIntf::LuaRef::popFromStack(L);
        
        run(tensorRef, builderRef);
        return builder->get_count();
    } catch (const LuaIntf::LuaException& e) {
        last_error_ = e.what();
        return -1;
    }
}

size_t ScriptContext::get_memory_usage() {
    return ctx_.gc(LUA_GCCOUNT) * 1024 + ctx_.gc(LUA_GCCOUNTB);
}

void ScriptContext::collect_garbage() {
    ctx_.gc(LUA_GCCOLLECT);
}
