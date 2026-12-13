// Fuzzes LunaHook's pipe RPC decoder (src/NativeImpl/LunaHook/include/lunarpc.h): rpc::dispatch reads
// the Header, bounds-checks the payload and per-argument sizes (detail::Invoke::run / makeArg) and
// calls the handler registered for the id. One input = one message as read from the pipe.
#include "lunarpc_shim.h"

// All sums into `sink` are done in size_t (wrapping, defined): the handler arguments are fuzzer-controlled
// and a signed add here would be a harness-only UBSan overflow.
static volatile size_t sink;
template <class S> static void touch(const S &s) { for (auto c : s) sink += (size_t)c; }

static bool register_all()
{
  using namespace rpc;
  on<Id::InsertHook>([](std::wstring s) { touch(s); });
  on<Id::RemoveHook>([](uint64_t a) { sink += a; });
  on<Id::FindHook>([](SearchParam sp) { sink += (size_t)sp.length + (size_t)sp.codepage + (size_t)sp.text[0]; });
  on<Id::Detach>([]() { sink++; });
  on<Id::InsertPCHooks>([](int w) { sink += (size_t)w; });
  on<Id::QueryI18N>([]() { sink++; });
  on<Id::RespondI18N>([](LANG_STRINGS_HOOK l, std::string s) { sink += (size_t)l; touch(s); });
  on<Id::SetDetectedCodepage>([](DWORD cp, uint64_t a) { sink += (size_t)cp + (size_t)a; });
  on_ctx<Id::NotifyText>([](DWORD pid, HOSTINFO t, UINT cp, std::string m) { sink += (size_t)pid + (size_t)t + (size_t)cp; touch(m); });
  on_ctx<Id::NotifyTextW>([](DWORD, HOSTINFO t, std::wstring m) { sink += (size_t)t; touch(m); });
  on_ctx<Id::NotifyHookFound>([](DWORD, std::wstring a, std::wstring b) { touch(a); touch(b); });
  on_ctx<Id::NotifyHookRemoved>([](DWORD, uint64_t a) { sink += a; });
  on_ctx<Id::NotifyHookInserting>([](DWORD, uint64_t a, std::wstring c) { sink += a; touch(c); });
  on_ctx<Id::NotifyEmuGameInfo>([](DWORD, std::string a, std::string b, std::string c) { touch(a); touch(b); touch(c); });
  on_ctx<Id::RequestI18N>([](DWORD, LANG_STRINGS_HOOK l, std::string s) { sink += (size_t)l; touch(s); });
  on_ctx<Id::NotifyPreparedOK>([](DWORD) { sink++; });
  on_ctx<Id::OutputText>([](DWORD, RpcBlob b) { for (uint32_t i = 0; i < b.size; i++) sink += (size_t)b.data[i]; });
  return true;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
  static bool init = register_all();
  (void)init;
  // dispatch() memcpy's a whole Header from msg before looking at `total`: its callers (host.cpp's
  // pipe loop, the hook's reader) only hand it messages of at least sizeof(Header) bytes.
  if (size < sizeof(rpc::Header) || size > PIPE_BUFFER_SIZE)
    return -1;
  // Exact-size heap copy so reads past the message are caught by ASan.
  std::unique_ptr<BYTE[]> buf(new BYTE[size]);
  memcpy(buf.get(), data, size);
  rpc::dispatch(buf.get(), (uint32_t)size, 1);
  return 0;
}
