#!/usr/bin/env bash



















set -euo pipefail

die() { echo "error: $*" >&2; exit 1; }
step() { printf '\n==> %s\n' "$*"; }

INSTALL_DEPS=0
RUN_TESTS=0
GUI=OFF
INSTALLER=1
CLEAN=0

for arg in "$@"; do
    case "$arg" in
        --install-deps) INSTALL_DEPS=1 ;;
        --tests) RUN_TESTS=1 ;;
        --gui) GUI=ON ;;
        --no-installer) INSTALLER=0 ;;
        --clean) CLEAN=1 ;;
        -h|--help) sed -n '2,22p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) die "unknown option: $arg (see --help)" ;;
    esac
done

[[ "${MSYSTEM:-}" == "UCRT64" ]] || die "run this in an MSYS2 UCRT64 shell (MSYSTEM is '${MSYSTEM:-}'), or use build-installer.ps1"

cd "$(dirname "${BASH_SOURCE[0]}")/../.."
ROOT=$PWD

PACKAGES=(
    zip
    mingw-w64-ucrt-x86_64-gcc
    mingw-w64-ucrt-x86_64-cmake
    mingw-w64-ucrt-x86_64-ninja
    mingw-w64-ucrt-x86_64-pkgconf
    mingw-w64-ucrt-x86_64-cairo
    mingw-w64-ucrt-x86_64-pango
    mingw-w64-ucrt-x86_64-fribidi
    mingw-w64-ucrt-x86_64-python
    mingw-w64-ucrt-x86_64-ntldd
    mingw-w64-ucrt-x86_64-nsis
)

if [[ $INSTALL_DEPS == 1 ]]; then
    step "Installing packages"
    pacman -S --needed --noconfirm "${PACKAGES[@]}"
fi



missing=()
for tool in cmake ninja g++ pkg-config python ntldd zip; do
    command -v "$tool" >/dev/null 2>&1 || missing+=("$tool")
done
if [[ $INSTALLER == 1 ]]; then
    command -v makensis >/dev/null 2>&1 || missing+=("makensis")
fi
if (( ${#missing[@]} )); then
    die "missing: ${missing[*]}. Run this script with --install-deps, or: pacman -S --needed ${PACKAGES[*]}"
fi

pkg-config --exists cairo pangocairo fribidi || die "cairo, pango or fribidi is missing (--install-deps installs them)"

VERSION=$(sed -n 's/^project(menuu VERSION \([0-9][0-9.]*\).*/\1/p' CMakeLists.txt)
[[ -n "$VERSION" ]] || die "could not read the version from CMakeLists.txt"
PYVER=$(python -c 'import sys; print("%d.%d" % sys.version_info[:2])')

BUILD=${BUILD_DIR:-build-windows}
DIST=$ROOT/dist
STAGE=$DIST/stage/menuu
echo "menuu $VERSION, Python $PYVER, building in $BUILD, packaging into $DIST"



[[ $CLEAN == 1 ]] && rm -rf "$BUILD"
rm -rf "$DIST/stage"
mkdir -p "$STAGE" "$DIST"

step "Configuring"
cmake -S . -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="$(cygpath -m "$STAGE")" \
    -DMENUU_WINDOWS_GUI=$GUI \
    -DMENUU_BUILD_TESTS=$([[ $RUN_TESTS == 1 ]] && echo ON || echo OFF)

step "Building"
cmake --build "$BUILD"

if [[ $RUN_TESTS == 1 ]]; then
    step "Running the tests"
    ctest --test-dir "$BUILD" --output-on-failure
fi

step "Installing into $STAGE"
cmake --install "$BUILD"
strip --strip-unneeded "$STAGE/bin/menuu.exe" 2>/dev/null || true



[[ -f "$STAGE/bin/menuu.exe" ]] || die "cmake --install did not produce $STAGE/bin/menuu.exe"

if [[ ! -f "$STAGE/share/menuu/python/libmenuu/__init__.py" ]]; then
    echo "libmenuu was not installed by CMake, copying it from the sources"
    [[ -d libmenuu/libmenuu ]] || die "libmenuu/libmenuu (the Python package) is not in the source tree"
    mkdir -p "$STAGE/share/menuu/python"
    cp -r libmenuu/libmenuu "$STAGE/share/menuu/python/"
fi
mkdir -p "$STAGE/share/menuu"
[[ -f "$STAGE/share/menuu/LICENSE.txt" ]] || cp LICENSE "$STAGE/share/menuu/LICENSE.txt"
[[ -f "$STAGE/share/menuu/menuu.example.py" ]] || cp docs/menuu.py "$STAGE/share/menuu/menuu.example.py"




copy_dlls() {
    local binary=$1 line path unix
    while read -r line; do
        [[ "$line" == *"=>"* ]] || continue
        path=${line#*=> }
        path=${path% (0x*}
        [[ "$path" == "not found" ]] && continue
        unix=$(cygpath -u "$path")
        case "$unix" in
            "$MSYSTEM_PREFIX"/*) [[ -e "$STAGE/bin/${unix##*/}" ]] || cp "$unix" "$STAGE/bin/" ;;
        esac
    done < <(ntldd -R "$binary" 2>/dev/null)
}

step "Bundling DLLs"
copy_dlls "$STAGE/bin/menuu.exe"

step "Bundling the Python standard library"
PYSRC=$MSYSTEM_PREFIX/lib/python$PYVER
PYDST=$STAGE/lib/python$PYVER
[[ -d "$PYSRC" ]] || die "$PYSRC not found"
mkdir -p "$PYDST"

( cd "$PYSRC" && tar \
    --exclude='__pycache__' --exclude='*.pyc' \
    --exclude='test' --exclude='tests' --exclude='idlelib' --exclude='tkinter' --exclude='turtledemo' \
    --exclude='turtle.py' --exclude='ensurepip' --exclude='lib2to3' --exclude='config-*' --exclude='site-packages' \
    -cf - . ) | ( cd "$PYDST" && tar -xf - )
mkdir -p "$PYDST/site-packages"


while IFS= read -r ext; do
    copy_dlls "$ext"
done < <(find "$PYDST/lib-dynload" \( -name '*.dll' -o -name '*.pyd' \) 2>/dev/null)


python -m compileall -q -j 0 --invalidation-mode unchecked-hash "$PYDST" "$STAGE/share/menuu/python" \
    || echo "warning: could not byte-compile everything, menuu will still work but start a little slower"

if [[ -d "$MSYSTEM_PREFIX/etc/fonts" ]]; then
    step "Bundling the fontconfig configuration"
    mkdir -p "$STAGE/etc"
    cp -r "$MSYSTEM_PREFIX/etc/fonts" "$STAGE/etc/"
fi



step "Collecting licenses"
NOTICE=$STAGE/share/menuu/THIRD-PARTY.txt
LICENSES=$STAGE/share/menuu/licenses
mkdir -p "$LICENSES"

{
    echo "menuu $VERSION bundles the following MSYS2 packages. They are used under their own licenses, which are in the"
    echo "licenses directory next to this file. Source code and build recipes: https://packages.msys2.org/"
    echo
} > "$NOTICE"

{
    for f in "$STAGE"/bin/*.dll "$PYDST"/lib-dynload/*; do
        [[ -f "$f" ]] || continue
        base=${f##*/}

        for candidate in "$MSYSTEM_PREFIX/bin/$base" "$PYSRC/lib-dynload/$base"; do
            [[ -f "$candidate" ]] && { pacman -Qo "$candidate" 2>/dev/null | sed 's/.* is owned by //'; break; }
        done
    done
    pacman -Qo "$MSYSTEM_PREFIX/bin/python.exe" 2>/dev/null | sed 's/.* is owned by //'
} | sort -u > "$DIST/bundled-packages.txt"

while read -r pkg version; do
    [[ -n "${pkg:-}" ]] || continue
    echo "$pkg $version" >> "$NOTICE"
    short=${pkg#mingw-w64-ucrt-x86_64-}
    if [[ -d "$MSYSTEM_PREFIX/share/licenses/$short" ]]; then
        mkdir -p "$LICENSES/$short"
        cp -r "$MSYSTEM_PREFIX/share/licenses/$short/." "$LICENSES/$short/"
    fi
done < "$DIST/bundled-packages.txt"



step "Checking that the package works on its own"
SMOKE=$(mktemp -d)
cat > "$SMOKE/config.py" <<'PY'

import os, sys
import menuu
from libmenuu import core, settings
core.load_settings(settings.Settings())
print("python %s ok" % sys.version.split()[0])
sys.stdout.flush()
os._exit(0)
PY


CLEAN_PATH="$(cygpath -u "${SYSTEMROOT:-C:\\Windows}")/System32:$(cygpath -u "${SYSTEMROOT:-C:\\Windows}")"
output=$(env -i PATH="$CLEAN_PATH" SYSTEMROOT="${SYSTEMROOT:-C:\\Windows}" \
    "$STAGE/bin/menuu.exe" -cf "$(cygpath -m "$SMOKE/config.py")" 2>&1) || {
    echo "$output" >&2
    die "the packaged menuu.exe does not run on its own (see above)"
}
echo "$output"
[[ "$output" == *"python $PYVER"*"ok"* ]] || die "unexpected output from the packaged menuu.exe: $output"
rm -rf "$SMOKE"



ZIP=$DIST/menuu-$VERSION-windows-x64.zip
step "Making $ZIP"
rm -f "$ZIP"
( cd "$DIST/stage" && zip -qr "$ZIP" menuu )

if [[ $INSTALLER == 1 ]]; then
    SETUP=$DIST/menuu-$VERSION-setup.exe
    step "Making $SETUP"
    rm -f "$SETUP"

    MSYS2_ARG_CONV_EXCL='*' makensis -V2 \
        "-DVERSION=$VERSION" \
        "-DSTAGING=$(cygpath -w "$STAGE")" \
        "-DOUTFILE=$(cygpath -w "$SETUP")" \
        "$(cygpath -w "$ROOT/scripts/windows/installer.nsi")"
fi

RESULTS=("menuu-$VERSION-windows-x64.zip")
[[ $INSTALLER == 1 ]] && RESULTS+=("menuu-$VERSION-setup.exe")

( cd "$DIST" && sha256sum -- "${RESULTS[@]}" > SHA256SUMS.txt )

step "Done"
( cd "$DIST" && ls -lh -- "${RESULTS[@]}" SHA256SUMS.txt )
echo "in $DIST"