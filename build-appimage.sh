#!/usr/bin/env bash
# build-appimage.sh
# Builds the AppImage: the app with everything it needs, in one file.
#
# Usage:
#   ./build-appimage.sh          # build only
#   ./build-appimage.sh --run    # build, then start the AppImage
#
# Requirements (install with your package manager before running):
#   cmake, ninja, a C++23 compiler, python3 with venv, wget, OpenSSL 3, and the
#   MPFR and GMP development files
#
# Qt comes from the Qt Project (through aqtinstall) and not from the distro:
# some distros build theirs for newer CPUs only. It is kept in .appimage-build/
# together with linuxdeploy and appimagetool, so only the first run is slow.
#
# Builds are native: the AppImage is for the CPU architecture of the machine
# running this script (x86_64 or aarch64). It runs on distros with the same
# glibc or a newer one, which is why the releases are built on an older Ubuntu.
#
# Output:
#   dist/qt-calc-<arch>.AppImage
#   dist/qt-calc-<arch>.AppImage.zsync
# The name has no version in it, so that
#   https://github.com/wheat32/qt-calc/releases/latest/download/qt-calc-<arch>.AppImage
# is always the newest one. The app looks for its updates under this name too
# (src/releaseFeed.cpp), so do not change it.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BUILD_ROOT="${SCRIPT_DIR}/.appimage-build"
APPDIR="${BUILD_ROOT}/AppDir"
TOOLS_DIR="${BUILD_ROOT}/tools"
OUTPUT_DIR="${SCRIPT_DIR}/dist"
APP_ID="io.github.wheat32.QtCalc"
REPOSITORY_OWNER="wheat32"
REPOSITORY_NAME="qt-calc"

# -- Color helpers -------------------------------------------------------------
GREEN='\033[0;32m'; YELLOW='\033[1;33m'; RED='\033[0;31m'; NC='\033[0m'
info()  { echo -e "${GREEN}[build-appimage]${NC} $*"; }
warn()  { echo -e "${YELLOW}[build-appimage]${NC} $*"; }
die()   { echo -e "${RED}[build-appimage] ERROR:${NC} $*" >&2; exit 1; }

# -- Download helper -----------------------------------------------------------
# Downloads to a temporary name first, so a failed download never leaves a
# partial file that the next run would take for a finished one.
download() {
    local url="$1" dest="$2"
    local partial="${dest}.part"
    rm -f "${partial}"
    if ! wget -q --show-progress -O "${partial}" "${url}"; then
        rm -f "${partial}"
        die "Download failed: ${url}"
    fi
    mv "${partial}" "${dest}"
}

# -- Target architecture -------------------------------------------------------
# -march keeps the app itself to what every CPU of the architecture can run,
# whatever the compiler's own default is.
case "$(uname -m)" in
    x86_64)
        APPIMAGE_ARCH="x86_64"         # linuxdeploy, appimagetool and the output
        QT_HOST="linux"                # aqt's name for the kind of machine
        QT_ARCH_PATTERN='gcc_64$'      # "linux_gcc_64"
        QT_DIR_NAME="gcc_64"           # the folder aqt installs into
        MARCH="x86-64"
        ;;
    aarch64)
        APPIMAGE_ARCH="aarch64"
        QT_HOST="linux_arm64"
        QT_ARCH_PATTERN='gcc_arm64$'   # "linux_gcc_arm64"
        QT_DIR_NAME="gcc_arm64"
        MARCH="armv8-a"
        ;;
    *)
        die "Unsupported architecture: $(uname -m) (supported: x86_64, aarch64)"
        ;;
esac
# appimagetool reads ARCH to choose which AppImage runtime to embed.
export ARCH="${APPIMAGE_ARCH}"
OUTPUT="${OUTPUT_DIR}/qt-calc-${APPIMAGE_ARCH}.AppImage"
info "Target architecture: ${APPIMAGE_ARCH}"

# -- Sanity checks -------------------------------------------------------------
for tool in cmake ninja python3 wget; do
    command -v "${tool}" >/dev/null 2>&1 || die "${tool} is not installed"
done

# -- Install Qt with aqt -------------------------------------------------------
# "6" is always the newest 6.x release, and never a future Qt 7. Set QT_VERSION
# to build with a certain one, which also works offline once it is installed.
QT_SPEC="6"
QT_CACHE="${BUILD_ROOT}/qt"
AQT_VENV="${BUILD_ROOT}/aqt-venv"
QT_VERSION="${QT_VERSION:-}"

if [[ -z "${QT_VERSION}" || ! -x "${QT_CACHE}/${QT_VERSION}/${QT_DIR_NAME}/bin/qmake6" ]]; then
    python3 -m venv "${AQT_VENV}"
    "${AQT_VENV}/bin/pip" install --quiet aqtinstall
    if [[ -z "${QT_VERSION}" ]]; then
        info "Looking up the newest Qt ${QT_SPEC}.x..."
        QT_VERSION=$("${AQT_VENV}/bin/aqt" list-qt "${QT_HOST}" desktop --spec "${QT_SPEC}" --latest-version)
        [[ -n "${QT_VERSION}" ]] || die "Could not look up the newest Qt ${QT_SPEC}.x version"
    fi
fi
QT_DIR="${QT_CACHE}/${QT_VERSION}/${QT_DIR_NAME}"

# SVG and Wayland are part of the base install, so no modules are asked for.
if [[ ! -x "${QT_DIR}/bin/qmake6" ]]; then
    QT_ARCH=$("${AQT_VENV}/bin/aqt" list-qt "${QT_HOST}" desktop --arch "${QT_VERSION}" \
        | tr ' ' '\n' | grep -m1 "${QT_ARCH_PATTERN}")
    [[ -n "${QT_ARCH}" ]] || die "Qt ${QT_VERSION} is not available for ${QT_HOST}"
    info "Installing Qt ${QT_VERSION} (${QT_ARCH})..."
    "${AQT_VENV}/bin/aqt" install-qt "${QT_HOST}" desktop "${QT_VERSION}" "${QT_ARCH}" -O "${QT_CACHE}"
fi
export QMAKE="${QT_DIR}/bin/qmake6"
[[ -x "${QMAKE}" ]] || die "qmake6 not found at ${QMAKE}"
info "Using Qt ${QT_VERSION}"

# -- Build the app -------------------------------------------------------------
# CMAKE_ARGS passes more options on, e.g. -DUPDATE_FEED_URL=... to try out an
# update that is not released yet.
info "Building the app (Release)..."
# shellcheck disable=SC2086 # CMAKE_ARGS is a list
cmake -S "${SCRIPT_DIR}/src" -B "${BUILD_ROOT}/native" -G Ninja \
      -DCMAKE_BUILD_TYPE=Release \
      -DBUILD_TESTING=OFF \
      -DREQUIRE_TRANSLATIONS=ON \
      -DCMAKE_PREFIX_PATH="${QT_DIR}" \
      -DCMAKE_CXX_FLAGS="-march=${MARCH}" \
      ${CMAKE_ARGS:-}
cmake --build "${BUILD_ROOT}/native" --parallel

info "Installing into the AppDir..."
rm -rf "${APPDIR}"
cmake --install "${BUILD_ROOT}/native" --prefix "${APPDIR}/usr" --strip

# appimagetool looks for the AppStream metadata under its old name only.
ln -s "${APP_ID}.metainfo.xml" "${APPDIR}/usr/share/metainfo/${APP_ID}.appdata.xml"
# The AppImage's thumbnail (.DirIcon) is made from a PNG, which is a render of
# the SVG. After changing the SVG, renew it with:
#   rsvg-convert -w 256 -h 256 io.github.wheat32.QtCalc.svg -o appimage/io.github.wheat32.QtCalc.png
cp "${SCRIPT_DIR}/appimage/${APP_ID}.png" "${APPDIR}/${APP_ID}.png"

# -- Download linuxdeploy and appimagetool (kept after the first run) ----------
LINUXDEPLOY="${TOOLS_DIR}/linuxdeploy-${APPIMAGE_ARCH}.AppImage"
LINUXDEPLOY_QT="${TOOLS_DIR}/linuxdeploy-plugin-qt-${APPIMAGE_ARCH}.AppImage"
APPIMAGETOOL="${TOOLS_DIR}/appimagetool-${APPIMAGE_ARCH}.AppImage"

mkdir -p "${TOOLS_DIR}"
declare -A TOOL_URLS=(
    ["${LINUXDEPLOY}"]="https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-${APPIMAGE_ARCH}.AppImage"
    ["${LINUXDEPLOY_QT}"]="https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-${APPIMAGE_ARCH}.AppImage"
    ["${APPIMAGETOOL}"]="https://github.com/AppImage/appimagetool/releases/download/continuous/appimagetool-${APPIMAGE_ARCH}.AppImage"
)
# -s, not -f: an empty file is a failed download from before.
for dest in "${!TOOL_URLS[@]}"; do
    if [[ ! -s "${dest}" ]]; then
        info "Downloading $(basename "${dest}")..."
        download "${TOOL_URLS[${dest}]}" "${dest}"
    fi
    chmod +x "${dest}"
done

# -- Bundle the libraries ------------------------------------------------------
# linuxdeploy looks for libraries like the dynamic linker does, so it has to be
# told about Qt, which is in no system folder. It also gives the app a run path
# to the bundled libraries, so no LD_LIBRARY_PATH is needed at run time, which
# would reach the programs the app starts (the web browser) too.
# NO_STRIP: the strip in linuxdeploy cannot read newer distros' libraries.
# GMP is named because linuxdeploy would leave it to the system, and OpenSSL
# because Qt opens it while running, for the update check, so linuxdeploy does
# not know that it is needed.
info "Bundling libraries..."
export NO_STRIP=1
export APPIMAGE_EXTRACT_AND_RUN=1

# Prints where the system has a library.
find_library() {
    local path
    # Reads to the end: leaving early would end ldconfig, and the script with it.
    path=$(ldconfig -p | awk -v name="$1" -v arch="${APPIMAGE_ARCH//_/-}" \
        '$1 == name && $0 ~ arch && found == "" {found = $NF} END {print found}')
    [[ -n "${path}" ]] || die "$1 not found"
    echo "${path}"
}
GMP=$(find_library libgmp.so.10)
SSL=$(find_library libssl.so.3)
CRYPTO=$(find_library libcrypto.so.3)

export LD_LIBRARY_PATH="${QT_DIR}/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}"
"${LINUXDEPLOY}" \
    --appdir        "${APPDIR}" \
    --executable    "${APPDIR}/usr/bin/qt-calc" \
    --library       "${GMP}" \
    --library       "${SSL}" \
    --library       "${CRYPTO}" \
    --desktop-file  "${APPDIR}/usr/share/applications/${APP_ID}.desktop" \
    --icon-file     "${APPDIR}/usr/share/icons/hicolor/scalable/apps/${APP_ID}.svg" \
    --custom-apprun "${SCRIPT_DIR}/appimage/AppRun"

info "Bundling Qt's plugins..."
"${LINUXDEPLOY_QT}" --appdir "${APPDIR}"

# The plugin leaves out Wayland.
info "Bundling Qt's Wayland support..."
PLUGINS="${APPDIR}/usr/plugins"
cp "${QT_DIR}/plugins/platforms/libqwayland.so" "${PLUGINS}/platforms/"
WAYLAND_ARGS=(--deploy-deps-only "${PLUGINS}/platforms")
for kind in wayland-shell-integration wayland-graphics-integration-client wayland-decoration-client; do
    mkdir -p "${PLUGINS}/${kind}"
    cp "${QT_DIR}/plugins/${kind}/"*.so "${PLUGINS}/${kind}/"
    WAYLAND_ARGS+=(--deploy-deps-only "${PLUGINS}/${kind}")
done
"${LINUXDEPLOY}" --appdir "${APPDIR}" "${WAYLAND_ARGS[@]}"

for library in libgmp.so.10 libssl.so.3 libcrypto.so.3 libQt6WaylandClient.so.6; do
    [[ -e "${APPDIR}/usr/lib/${library}" ]] || die "${library} was not bundled"
done

# The app's translations are compiled in. Qt's own (the buttons of its dialogs)
# come from here.
compgen -G "${APPDIR}/usr/translations/qtbase_*.qm" >/dev/null \
    || die "Qt's translations were not bundled into ${APPDIR}/usr/translations"

# -- Create the AppImage -------------------------------------------------------
# The update information lets AppImageUpdate, Gear Lever and the like update the
# AppImage too, with the .zsync file that is written beside it.
UPDATE_INFORMATION="gh-releases-zsync|${REPOSITORY_OWNER}|${REPOSITORY_NAME}|latest|$(basename "${OUTPUT}").zsync"

mkdir -p "${OUTPUT_DIR}"
rm -f "${OUTPUT}" "${OUTPUT}.zsync"
info "Creating ${OUTPUT}..."
# --no-appstream: the check of the metainfo opens the links in it, so a new
# screenshot would fail it until it is on GitHub. CI checks it on its own.
# appimagetool downloads the AppImage runtime, so a server that is briefly
# unreachable fails it: try again before giving up.
PACKAGE_ATTEMPTS=4
PACKAGE_RETRY_SECONDS=15
attempt=1
until (cd "${OUTPUT_DIR}" && "${APPIMAGETOOL}" --no-appstream \
        --updateinformation "${UPDATE_INFORMATION}" "${APPDIR}" "${OUTPUT}"); do
    (( attempt < PACKAGE_ATTEMPTS )) || die "appimagetool failed ${PACKAGE_ATTEMPTS} times; see its output above."
    warn "appimagetool failed (attempt ${attempt} of ${PACKAGE_ATTEMPTS}); trying again in ${PACKAGE_RETRY_SECONDS} s..."
    sleep "${PACKAGE_RETRY_SECONDS}"
    attempt=$(( attempt + 1 ))
done
info "Done: ${OUTPUT}"

# -- Optional start ------------------------------------------------------------
if [[ "${1:-}" == "--run" ]]; then
    unset APPIMAGE_EXTRACT_AND_RUN LD_LIBRARY_PATH
    "${OUTPUT}"
fi
