// Fuzzes mecab_parse (NativeUtils/tools.cpp -> upstream's MeCab fork, Tagger::parseToNode: tokenizer,
// char property, viterbi) on the text LunaTranslator tokenizes for furigana/word splitting. The tagger
// is created once with mecab_init on the IPA dictionary from Debian's mecab-ipadic-utf8 (read-only);
// parseToNode resets its lattice per call, so no state carries between inputs.
#include "nativeutils_api.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
static volatile size_t sink;
static void cb(const char *surf, const char *feat) { sink += strlen(surf) + strlen(feat); }
static void *tagger;
extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
  char dic[] = "/var/lib/mecab/dic/ipadic-utf8";
  tagger = mecab_init(dic);
  if (!tagger) { fprintf(stderr, "mecab_init(%s) failed\n", dic); abort(); }
  return 0;
}
extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  if (!tagger) LLVMFuzzerInitialize(nullptr, nullptr);
  std::string s((const char *)data, size);
  mecab_parse(tagger, s.data(), cb);
  return 0;
}
