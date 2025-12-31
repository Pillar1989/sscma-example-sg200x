#include "lua_binding.h"
#include "image_view.h"
#include "tensor_view.h"
#include "result_builder.h"
#include "native_ops.h"
#include <iostream>
#include <cstdlib>
#include "LuaIntf.h"

int luaopen_img(lua_State* L);
int luaopen_sscma(lua_State* L);

static void lua_log(const char* msg) {
    std::cout << "[Lua] " << msg << std::endl;
}

static void lua_log_info(const char* msg) {
    std::cout << "[INFO] " << msg << std::endl;
}

static void lua_log_warn(const char* msg) {
    std::cerr << "[WARN] " << msg << std::endl;
}

static void lua_log_error(const char* msg) {
    std::cerr << "[ERROR] " << msg << std::endl;
}

static int result_builder_add_box(ResultBuilder* builder, float x, float y, float w, float h, float score, int class_id, const char* label) {
    return builder->add_box(x, y, w, h, score, class_id, label);
}

static int result_builder_add_keypoint(ResultBuilder* builder, float x, float y, float score, int point_id) {
    return builder->add_keypoint(x, y, score, point_id);
}

static int result_builder_add_mask(ResultBuilder* builder, const int32_t* data, int width, int height) {
    return builder->add_mask(data, width, height);
}

static int result_builder_get_count(ResultBuilder* builder) {
    return builder->get_count();
}

static void result_builder_clear(ResultBuilder* builder) {
    builder->clear();
}

void register_all_bindings(lua_State* L) {
    luaopen_img(L);
    luaopen_sscma(L);

    LuaIntf::LuaBinding(L)
        .beginModule("binding")
            .addFunction("log", &lua_log)
            .addFunction("info", &lua_log_info)
            .addFunction("warn", &lua_log_warn)
            .addFunction("error", &lua_log_error)
        .endModule()
        .beginClass<ResultBuilder>("ResultBuilder")
            .addFunction("add_box", &result_builder_add_box)
            .addFunction("add_keypoint", &result_builder_add_keypoint)
            .addFunction("add_mask", &result_builder_add_mask)
            .addProperty("count", &result_builder_get_count)
            .addFunction("clear", &result_builder_clear)
        .endClass();
}
