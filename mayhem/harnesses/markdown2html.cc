// Fuzzes Markdown2Html (NativeUtils/tools.cpp -> md4c md_html, GitHub dialect): renders Markdown that
// arrives from LLM / dictionary replies. The API takes a NUL-terminated C string.
#include "nativeutils_api.h"
#include <cstring>
#include <string>
static volatile size_t sink;
static void cb(const char *html) { sink += strlen(html); }
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  std::string s((const char *)data, size);
  Markdown2Html(s.c_str(), cb);
  return 0;
}
