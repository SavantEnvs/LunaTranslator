// The C ABI exported by libNativeUtils (DECLARE_API in src/NativeImpl/NativeUtils/tools.cpp); the
// Python side binds the same signatures in src/LunaTranslator/NativeUtils.py.
#pragma once
#include <cstddef>
#include <cstdint>
extern "C" {
void glens_parse_response(const char *data, size_t size, void (*cb)(const char *, float, float, float, float));
void Markdown2Html(const char *str, void (*cb)(const char *));
void *mecab_init(char *utf8path);
void mecab_end(void *tagger);
bool mecab_parse(void *tagger, char *utf8string, void (*callback)(const char *, const char *));
const char *mecab_dictionary_codec(void *tagger);
size_t levenshtein_distance(size_t len1, const wchar_t *string1, size_t len2, const wchar_t *string2);
}
