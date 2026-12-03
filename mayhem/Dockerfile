# syntax=docker/dockerfile:1.7
#
# Commit image for runanywhere-sdks: builds the C++ core (rac_commons) with all ML engines off and
# links the fuzz harnesses in mayhem/ against it. Upstream's root .dockerignore drops .git, so the
# build context filter for this Dockerfile is mayhem/Dockerfile.dockerignore (BuildKit picks it up).
FROM ghcr.io/savantenvs/base:20261023

ARG COMMIT
ARG REPO_URL
ARG SOURCE_DATE_EPOCH
ARG SANITIZER_FLAGS
ARG COVERAGE_FLAGS=
ARG MAYHEM_JOBS=

# System zlib + bzip2 so core/CMakeLists.txt does not fetch/bundle them; cmake/ninja for the build.
USER root
RUN [ -n "$SOURCE_DATE_EPOCH" ] && repro-sources-list.sh || true ; \
    apt-get update && apt-get install -yq --no-install-recommends \
        zlib1g-dev libbz2-dev cmake ninja-build python3-venv \
 && rm -rf /var/lib/apt/lists/*

# Everything upstream's CMake FetchContent and IDL codegen would download, pinned (tag + commit /
# sha256) and cached under /opt/toolchains/deps (SPEC §6.2 item 19). build.sh points
# FETCHCONTENT_SOURCE_DIR_<NAME> at these with FETCHCONTENT_FULLY_DISCONNECTED=ON.
ARG DEPS=/opt/toolchains/deps
RUN set -eux; fetch() { name=$1; repo=$2; tag=$3; sha=$4; d=$DEPS/$name; \
      git clone -q --depth 1 --branch "$tag" "https://github.com/$repo.git" "$d/src"; \
      test "$(git -C "$d/src" rev-parse HEAD)" = "$sha"; rm -rf "$d/src/.git"; }; \
    fetch nlohmann_json-3.12.0 nlohmann/json v3.12.0 55f93686c01528224f448c19128836e7df245f72; \
    fetch libarchive-3.8.7 libarchive/libarchive v3.8.7 ded82291ab41d5e355831b96b0e1ff49e24d8939; \
    fetch abseil-20260107.1 abseil/abseil-cpp 20260107.1 255c84dadd029fd8ad25c5efb5933e47beaa00c7; \
    fetch protobuf-35.1 protocolbuffers/protobuf v35.1 35cd01f9fe9afbeea38cc7b979a3b6bfcde82c03; \
    fetch googletest-1.17.0 google/googletest v1.17.0 52eb8108c5bdec04579160ae17225d66034bd723; \
    chmod -R a+rX $DEPS
# protoc 35.1 (sha256 from upstream idl/codegen/protoc.sha256), laid out as bootstrap_protoc.sh's
# cache ($RAC_PROTOC_CACHE/<ver>/bin/protoc).
RUN set -eux; d=$DEPS/protoc-35.1; mkdir -p $d/35.1; \
    curl -fsSL -o /tmp/protoc.zip https://github.com/protocolbuffers/protobuf/releases/download/v35.1/protoc-35.1-linux-x86_64.zip; \
    echo "6930ebf62bd4ea607b98fff052596c6ee564b9835b4ce172c75a3f53ae9d91b7  /tmp/protoc.zip" | sha256sum -c -; \
    unzip -q /tmp/protoc.zip -d $d/35.1; rm /tmp/protoc.zip; chmod -R a+rX $d
# Python runtime the IDL generators import (bootstrap_pyproto.sh pins protobuf>=6.33,<7 + pyyaml).
RUN python3 -m venv /opt/toolchains/python/pyproto \
 && /opt/toolchains/python/pyproto/bin/pip install --no-cache-dir 'protobuf==6.33.0' 'pyyaml==6.0.2' \
 && chmod -R a+rX /opt/toolchains/python
ENV RAC_PROTOC_CACHE=/opt/toolchains/deps/protoc-35.1 \
    RAC_PROTOC_NO_DOWNLOAD=1 \
    RAC_PYTHON=/opt/toolchains/python/pyproto/bin/python3 \
    RAC_PY_NO_INSTALL=1

USER mayhem
WORKDIR /mayhem
COPY --chown=2000:2000 . /mayhem

RUN if [ -x /opt/mayhem/ccache/prefill ]; then /opt/mayhem/ccache/prefill bash mayhem/build.sh; \
    else bash mayhem/build.sh; fi

RUN if [ -f mayhem/test.sh ]; then bash mayhem/test.sh; else echo "no mayhem/test.sh — repo ships no functional tests"; fi

LABEL org.opencontainers.image.source="${REPO_URL}" \
      org.opencontainers.image.revision="${COMMIT}" \
      rlenv.tier="commit" \
      rlenv.source_date_epoch="${SOURCE_DATE_EPOCH}" \
      rlenv.user="mayhem"

USER mayhem
WORKDIR /mayhem
