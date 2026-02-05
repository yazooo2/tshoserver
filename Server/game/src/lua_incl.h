#if !defined(_MSC_VER) && defined(__cplusplus)
extern "C" {
#endif

#include <lua/lua.h>
#include <lua/lauxlib.h>
#include <lua/lualib.h>

#ifndef ALUA
#define ALUA(name) int name(lua_State* L)
#endif

#if !defined(_MSC_VER) && defined(__cplusplus)
}
#endif
