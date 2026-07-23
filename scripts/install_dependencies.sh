#!/usr/bin/env bash
set -euo pipefail

# ------------------------------------------------------------------------------
# build_deps.sh
#
# Parameters:
#   --install-prefix PATH   Where "make install" installs into
#   --prefix-path    PATH   What CMake uses to find dependencies (CMAKE_PREFIX_PATH)
#   -j, --jobs       N      Parallelism (default: nproc)
#   --workdir        PATH   Where repos/build dirs live (default: cwd)
#
# Defaults are your current values.
# ------------------------------------------------------------------------------

INSTALL_PREFIX_DEFAULT="/home/timothybanks/sandbox/usr/local"
PREFIX_PATH_DEFAULT="/home/timothybanks/sandbox/usr/local"

INSTALL_PREFIX="$INSTALL_PREFIX_DEFAULT"
PREFIX_PATH="$PREFIX_PATH_DEFAULT"
JOBS="$(command -v nproc >/dev/null 2>&1 && nproc || sysctl -n hw.ncpu || echo 8)"
WORKDIR="$(pwd)"

usage() {
  cat <<EOF
Usage: $0 [options]

Options:
  --install-prefix PATH   Install prefix (default: $INSTALL_PREFIX_DEFAULT)
  --prefix-path PATH      Prefix path for dependency discovery (default: $PREFIX_PATH_DEFAULT)
  -j, --jobs N            Parallel jobs (default: $JOBS)
  --workdir PATH          Working directory for clones/builds (default: current directory)
  -h, --help              Show help
EOF
}

while [[ $# -gt 0 ]]; do
  case "$1" in
    --install-prefix) INSTALL_PREFIX="$2"; shift 2 ;;
    --prefix-path)    PREFIX_PATH="$2"; shift 2 ;;
    -j|--jobs)        JOBS="$2"; shift 2 ;;
    --workdir)        WORKDIR="$2"; shift 2 ;;
    -h|--help)        usage; exit 0 ;;
    *) echo "Unknown arg: $1" >&2; usage; exit 2 ;;
  esac
done

mkdir -p "$WORKDIR"
cd "$WORKDIR"

log() { printf "\n\033[1m==> %s\033[0m\n" "$*"; }

cmake_configure_build_install() {
  local src_dir="$1"
  local build_dir="$2"
  shift 2
  mkdir -p "$build_dir"
  cmake -S "$src_dir" -B "$build_dir" \
    -DCMAKE_INSTALL_PREFIX="$INSTALL_PREFIX" \
    -DCMAKE_PREFIX_PATH="$PREFIX_PATH" \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_STANDARD=23 \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    "$@"
  cmake --build "$build_dir" -j"$JOBS"
  cmake --install "$build_dir"
}

git_clone_if_missing() {
  local dir="$1"; shift
  if [[ -d "$dir/.git" ]]; then
    log "$dir already exists; skipping clone"
  else
    log "Cloning $dir"
    git clone "$@" "$dir"
  fi
}

# ------------------------------------------------------------------------------
# Boost
# ------------------------------------------------------------------------------
log "Boost 1.90.0"
git_clone_if_missing boost --branch boost-1.90.0 --depth 1 https://github.com/boostorg/boost.git
pushd boost >/dev/null
git submodule update --init --recursive
./bootstrap.sh --prefix="$INSTALL_PREFIX"
./b2 -j"$JOBS" install
popd >/dev/null

# ------------------------------------------------------------------------------
# GoogleTest
# ------------------------------------------------------------------------------
log "GoogleTest v1.17.0"
git_clone_if_missing googletest --depth 1 --branch v1.17.0 https://github.com/google/googletest.git
cmake_configure_build_install googletest googletest/build \
  -DBUILD_GMOCK=ON \
  -DINSTALL_GTEST=ON \
  -Dgtest_build_tests=OFF

# ------------------------------------------------------------------------------
# llvm/clang
# Note: Your original snippet didn’t set an install prefix; this script installs
#       LLVM globally.  This might require sudo access
# ------------------------------------------------------------------------------
log "LLVM/Clang llvmorg-22.1.0"
git_clone_if_missing llvm-project --depth 1 --branch llvmorg-22.1.0 https://github.com/llvm/llvm-project.git
pushd llvm-project >/dev/null
git submodule update --init --recursive
cmake -S llvm -B llvm/build \
  -DCMAKE_BUILD_TYPE=Release \
  -DLLVM_ENABLE_PROJECTS="clang;clang-tools-extra;lldb;lld" \
  -DLLVM_ENABLE_RUNTIMES="compiler-rt;libcxx;libcxxabi;libunwind" \
  -DLLVM_TARGETS_TO_BUILD="X86"
cmake --build llvm/build -j"$JOBS"
cmake --install llvm/build
popd >/dev/null

# ------------------------------------------------------------------------------
# spdlog
# ------------------------------------------------------------------------------
log "spdlog v1.15.0"
git_clone_if_missing spdlog --depth 1 --branch v1.15.0 https://github.com/gabime/spdlog.git
cmake_configure_build_install spdlog spdlog/build \
  -DSPDLOG_USE_STD_FORMAT=ON

# ------------------------------------------------------------------------------
# numactl / libnuma (Autotools)
# ------------------------------------------------------------------------------
log "numactl v2.0.19"
apt update && sudo apt install git build-essential autoconf automake libtool
git_clone_if_missing numactl --depth 1 --branch v2.0.19 https://github.com/numactl/numactl.git
pushd numactl >/dev/null
autoreconf -i -f
./configure --prefix="$INSTALL_PREFIX"
make -j"$JOBS"
make install
popd >/dev/null

log "All done."
echo "Installed into: $INSTALL_PREFIX"
echo "CMAKE_PREFIX_PATH used: $PREFIX_PATH"
