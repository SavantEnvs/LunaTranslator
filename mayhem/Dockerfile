# syntax=docker/dockerfile:1.7
# Commit image for LunaTranslator's Linux-buildable native code (src/NativeImpl/NativeUtils) and the
# header-only LunaHook pipe RPC (src/NativeImpl/LunaHook/include/lunarpc.h).
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# protoc + libprotobuf-lite (3.21.12 in trixie, the version upstream pins on Windows) for the Google
# Lens protobuf code; mecab-ipadic-utf8 is the compiled MeCab dictionary the mecab target loads.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        protobuf-compiler libprotobuf-dev mecab-ipadic-utf8 \
 && rm -rf /var/lib/apt/lists/*

# Upstream's CMake FetchContent dependencies, pinned by commit and cached so build.sh configures
# offline (FETCHCONTENT_SOURCE_DIR_<NAME> + FETCHCONTENT_FULLY_DISCONNECTED). These libraries are
# compiled by build.sh as part of NativeUtils (they are the parsers its exports run).
ARG MD4C_REV=472c417005c2c71b8617de4f7b8d6b30411d78f4
ARG TINYAES_REV=23856752fbd139da0b8ca6e471a13d5bcc99a08d
ARG RAPIDFUZZ_REV=4568f5f2dcbb6d27412ce7da60b832029dc3f892
ARG MECAB_REV=f228e1c179431df994a47dada47cb8fff97144bc
RUN set -e; fetch() { d=/opt/toolchains/deps/$1/src; mkdir -p "$d"; cd "$d"; git init -q; \
      git fetch -q --depth 1 "$2" "$3"; git checkout -q FETCH_HEAD; \
      [ "$(git rev-parse HEAD)" = "$3" ]; rm -rf .git; }; \
    fetch md4c-0.5.3 https://github.com/mity/md4c "$MD4C_REV"; \
    fetch tiny-aes-c-2385675 https://github.com/kokke/tiny-AES-c "$TINYAES_REV"; \
    fetch rapidfuzz-cpp-4568f5f https://github.com/rapidfuzz/rapidfuzz-cpp "$RAPIDFUZZ_REV"; \
    fetch mecab-f228e1c https://github.com/HIllya51/mecab "$MECAB_REV"; \
    # upstream's libmecab.cmake rewrites the fetched mecab sources on first configure and then skips
    # that step once `writeonceflag` exists; apply the same rewrite here since deps/ is read-only.
    m=/opt/toolchains/deps/mecab-f228e1c/src/mecab/src; \
    for f in $(grep -l register "$m"/*.cpp "$m"/*.h); do sed -i 's/register//g' "$f"; done; \
    { printf '\n  template <class Argv1, class Argv2, class Result>\n  struct std_binary_function_FUCK\n  {\n    typedef Argv1 first_argument_type;\n    typedef Argv2 second_argument_type;\n    typedef Result result_type;\n  };\n'; \
      sed 's/std::binary_function/std_binary_function_FUCK/g' "$m/dictionary.cpp"; } > /tmp/d.cpp && mv /tmp/d.cpp "$m/dictionary.cpp"; \
    sed -i 's/__declspec(dllexport)//g; s/__declspec(dllimport)//g' "$m/mecab.h"; \
    touch "$m/writeonceflag"; \
    chown -R 0:0 /opt/toolchains/deps; chmod -R a+rX,go-w /opt/toolchains/deps

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
