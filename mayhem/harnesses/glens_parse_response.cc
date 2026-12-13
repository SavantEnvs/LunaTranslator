// Fuzzes glens_parse_response (NativeUtils/needprotobuf/glens_1.cpp): parses a Google Lens
// LensOverlayServerResponse protobuf (the HTTP response body the Lens OCR engine receives) and walks
// paragraphs/lines/words.
#include "nativeutils_api.h"
#include <cstring>
static volatile size_t sink;
static volatile float fsink;
static void cb(const char *s, float x, float y, float w, float h)
{
  sink += strlen(s);
  fsink = x + y + w + h;
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  glens_parse_response((const char *)data, size, cb);
  return 0;
}
