// Minimal Linux stand-ins for the Win32 types LunaHook/include/lunarpc.h and const.h use, so the
// header-only RPC codec (hook <-> host named-pipe messages) compiles unchanged off Windows.
#pragma once
#include <array>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>
typedef uint8_t BYTE;
typedef uint32_t DWORD;
typedef unsigned int UINT;
typedef void *HANDLE;
// WriteFile stub: the codec's call() side writes the encoded message here.
inline std::vector<BYTE> &shim_pipe() { static std::vector<BYTE> v; return v; }
inline int WriteFile(HANDLE, const void *buf, DWORD n, DWORD *w, void *)
{
  shim_pipe().assign((const BYTE *)buf, (const BYTE *)buf + n);
  if (w) *w = n;
  return 1;
}
#include "const.h"
// SearchParam (types.h, MSVC-only) and LANG_STRINGS_HOOK only travel as fixed-size PODs.
struct SearchParam { BYTE pattern[30]; int length, offset, searchTime, maxRecords, codepage, padding, isjithook; uint64_t minAddress, maxAddress, address; wchar_t boundaryModule[120], exportModule[120], text[30]; };
enum LANG_STRINGS_HOOK : int { LANG_STRINGS_HOOK_0 };
#include "lunarpc.h"
