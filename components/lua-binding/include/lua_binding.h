#pragma once

#include "lua.h"

#define LUA_IMPL_EXPORT

void register_all_bindings(lua_State* L);
