// Known-answer tests for LunaTranslator's native code, built with the project's normal flags by
// mayhem/build.sh and run by mayhem/test.sh. Prints one "PASS <name>" / "FAIL <name>" line per check.
#include "nativeutils_api.h"
#include "lunarpc_shim.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

static int fails;
static void check(const char *name, bool ok, const std::string &got = "")
{
  printf("%s %s%s%s\n", ok ? "PASS" : "FAIL", name, ok ? "" : "  got: ", ok ? "" : got.c_str());
  if (!ok) fails++;
}

static std::string md_out;
static void md_cb(const char *s) { md_out = s; }

struct GlensHit { std::string text; float x, y, w, h; };
static std::vector<GlensHit> glens_hits;
static void glens_cb(const char *s, float x, float y, float w, float h) { glens_hits.push_back({s, x, y, w, h}); }

static std::string mecab_out;
static void mecab_cb(const char *surf, const char *) { mecab_out += surf; mecab_out += '|'; }

int main(int argc, char **argv)
{
  if (argc < 3) { fprintf(stderr, "usage: %s <glens-response.bin> <mecab-dicdir>\n", argv[0]); return 2; }

  Markdown2Html("# Title\n\nsome **bold** and `code`\n\n- a\n- b\n", md_cb);
  check("markdown2html_basic", md_out == "<h1>Title</h1>\n<p>some <strong>bold</strong> and <code>code</code></p>\n<ul>\n<li>a</li>\n<li>b</li>\n</ul>\n", md_out);
  Markdown2Html("| x | y |\n|---|---|\n| 1 | 2 |\n", md_cb);
  check("markdown2html_gfm_table", md_out.find("<table>") != std::string::npos && md_out.find("<td>2</td>") != std::string::npos, md_out);

  std::ifstream f(argv[1], std::ios::binary);
  std::string resp((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  glens_parse_response(resp.data(), resp.size(), glens_cb);
  check("glens_parse_response", glens_hits.size() == 1 && glens_hits[0].text == "Hello World" &&
        std::fabs(glens_hits[0].x - 0.5f) < 1e-6 && std::fabs(glens_hits[0].y - 0.25f) < 1e-6 &&
        std::fabs(glens_hits[0].w - 0.4f) < 1e-6 && std::fabs(glens_hits[0].h - 0.1f) < 1e-6,
        glens_hits.empty() ? "no paragraphs" : glens_hits[0].text);
  glens_hits.clear();
  glens_parse_response("\xff\xff\xff", 3, glens_cb);
  check("glens_parse_response_rejects_garbage", glens_hits.empty());

  void *tagger = mecab_init(argv[2]);
  check("mecab_init", tagger != nullptr);
  if (tagger)
  {
    char s[] = "すもももももももものうち";
    bool ok = mecab_parse(tagger, s, mecab_cb);
    check("mecab_parse_sumomo", ok && mecab_out == "すもも|も|もも|も|もも|の|うち|", mecab_out);
    const char *cs = mecab_dictionary_codec(tagger);
    std::string c = cs ? cs : "";
    for (auto &ch : c) ch = (char)toupper(ch);
    check("mecab_dictionary_codec", c == "UTF-8" || c == "UTF8", c);
    mecab_end(tagger);
  }

  check("levenshtein_distance", levenshtein_distance(6, L"kitten", 7, L"sitting") == 3);

  // RPC round trip: encode with rpc::call (captured by the WriteFile stub), decode with rpc::dispatch.
  std::string got_text;
  UINT got_cp = 0;
  HOSTINFO got_info = HOSTINFO::Console;
  DWORD got_ctx = 0;
  rpc::on_ctx<rpc::Id::NotifyText>([&](DWORD ctx, HOSTINFO t, UINT cp, std::string m) { got_ctx = ctx; got_info = t; got_cp = cp; got_text = m; });
  rpc::call<rpc::Id::NotifyText>(nullptr, HOSTINFO::Warning, 932u, std::string("hello rpc"));
  std::vector<BYTE> msg = shim_pipe();
  uint32_t id = rpc::dispatch(msg.data(), (uint32_t)msg.size(), 77);
  check("rpc_roundtrip_notifytext", id == (uint32_t)rpc::Id::NotifyText && got_text == "hello rpc" && got_cp == 932 && got_ctx == 77 && got_info == HOSTINFO::Warning, got_text);
  // A payload size larger than the message must not reach the handler.
  got_text.clear();
  uint32_t big = (uint32_t)msg.size();
  memcpy(msg.data() + 4, &big, 4);
  rpc::dispatch(msg.data(), (uint32_t)msg.size(), 77);
  check("rpc_rejects_oversized_payload", got_text.empty(), got_text);

  return fails ? 1 : 0;
}
