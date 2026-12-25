#!/usr/bin/env bash
# Rebuild + install Lumina from a git checkout on a test VM.
#
# Typical use from your workstation:
#   ssh -t myvm '~/lumina/scripts/rebuild-lumina.sh'
#   ssh -t myvm '~/lumina/scripts/rebuild-lumina.sh --branch qt6-conversion --clean'
#
# (-t gives sudo/doas a tty for the password prompt; omit it if you have
#  passwordless sudo, or use --no-install.)

set -euo pipefail

usage() {
    cat <<EOF
Usage: $(basename "$0") [options]

  -s, --src DIR       Lumina checkout (default: repo containing this script)
  -b, --branch NAME   Checkout this branch before building (default: current)
  -B, --build DIR     Build directory (default: <src>/build-rebuild-qt6)
  -p, --prefix DIR    Install prefix (default: /usr/local)
  -t, --type TYPE     CMAKE_BUILD_TYPE (default: Debug)
      --qt5           Build the Qt5 tree instead (WITH_QT6=OFF)
  -c, --clean         Wipe the build directory first (automatic if the
                      CMake cache came from a different path)
  -j, --jobs N        Parallel jobs (default: CPU count)
      --no-pull       Don't git fetch/pull
      --no-install    Build only, don't install
  -h, --help          Show this help

Full output is also written to <build>/rebuild.log.
EOF
}

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SRC="$(cd "$SCRIPT_DIR/.." && pwd)"
BRANCH=""
BUILD=""
PREFIX="/usr/local"
TYPE="Debug"
WITH_QT6="ON"
CLEAN=0
PULL=1
INSTALL=1
JOBS=""

while [ $# -gt 0 ]; do
    case "$1" in
        -s|--src)     SRC="$2"; shift ;;
        -b|--branch)  BRANCH="$2"; shift ;;
        -B|--build)   BUILD="$2"; shift ;;
        -p|--prefix)  PREFIX="$2"; shift ;;
        -t|--type)    TYPE="$2"; shift ;;
        --qt5)        WITH_QT6="OFF" ;;
        -c|--clean)   CLEAN=1 ;;
        -j|--jobs)    JOBS="$2"; shift ;;
        --no-pull)    PULL=0 ;;
        --no-install) INSTALL=0 ;;
        -h|--help)    usage; exit 0 ;;
        *) echo "Unknown option: $1" >&2; usage >&2; exit 2 ;;
    esac
    shift
done

# Use a dedicated build dir so we never collide with hand-made build-qt6/ etc.
if [ -z "$BUILD" ]; then
    if [ "$WITH_QT6" = "ON" ]; then BUILD="$SRC/build-rebuild-qt6"; else BUILD="$SRC/build-rebuild-qt5"; fi
fi

if [ -z "$JOBS" ]; then
    JOBS="$(nproc 2>/dev/null || sysctl -n hw.ncpu 2>/dev/null || echo 2)"
fi

# Privilege escalation for install (Linux: sudo, FreeBSD often: doas)
if [ "$(id -u)" -eq 0 ]; then
    SUDO=""
elif command -v sudo >/dev/null 2>&1; then
    SUDO="sudo"
elif command -v doas >/dev/null 2>&1; then
    SUDO="doas"
else
    SUDO=""
fi

step() { printf '\n\033[1;34m==> %s\033[0m\n' "$*"; }

mkdir -p "$BUILD"
LOG="$BUILD/rebuild.log"
: > "$LOG"
exec > >(tee -a "$LOG") 2>&1

START=$(date +%s)
step "Lumina rebuild on $(hostname) ($(uname -sr))"
echo "src=$SRC build=$BUILD prefix=$PREFIX type=$TYPE qt6=$WITH_QT6 jobs=$JOBS"

cd "$SRC"
if [ -n "$BRANCH" ]; then
    step "Checking out $BRANCH"
    [ "$PULL" -eq 1 ] && git fetch --all --prune
    git checkout "$BRANCH"
fi
if [ "$PULL" -eq 1 ]; then
    step "Pulling latest"
    git pull --ff-only
fi
echo "HEAD: $(git log -1 --oneline)"

# A CMakeCache from another path/source (copied or committed build dir) is
# unusable; wipe it instead of letting cmake fail.
if [ -f "$BUILD/CMakeCache.txt" ] && [ "$CLEAN" -eq 0 ]; then
    cached_src="$(sed -n 's/^CMAKE_HOME_DIRECTORY:INTERNAL=//p' "$BUILD/CMakeCache.txt")"
    cached_bin="$(sed -n 's/^CMAKE_CACHEFILE_DIR:INTERNAL=//p' "$BUILD/CMakeCache.txt")"
    if [ "$cached_src" != "$SRC" ] || [ "$cached_bin" != "$(cd "$BUILD" && pwd)" ]; then
        echo "Stale CMake cache (src=$cached_src, build=$cached_bin) — forcing clean"
        CLEAN=1
    fi
fi

if [ "$CLEAN" -eq 1 ]; then
    step "Cleaning $BUILD"
    # Keep the log we're writing to
    find "$BUILD" -mindepth 1 ! -name rebuild.log -exec rm -rf {} + 2>/dev/null || true
fi

step "Configuring"
cmake -S "$SRC" -B "$BUILD" \
    -DWITH_QT6="$WITH_QT6" \
    -DCMAKE_BUILD_TYPE="$TYPE" \
    -DCMAKE_INSTALL_PREFIX="$PREFIX"

step "Building ($JOBS jobs)"
cmake --build "$BUILD" --parallel "$JOBS"

if [ "$INSTALL" -eq 1 ]; then
    step "Installing to $PREFIX"
    $SUDO cmake --install "$BUILD"
fi

step "Done in $(( $(date +%s) - START ))s — $(git log -1 --oneline)"
