#!/usr/bin/env bash
# build-flatpak.sh
# Builds the Flatpak bundle.
#
# Usage:
#   ./build-flatpak.sh              # build only
#   ./build-flatpak.sh --install    # build and install for the current user
#
# Requirements (install with your package manager before running):
#   flatpak, flatpak-builder
#
# It is built with the newest KDE runtime on Flathub, which is installed for the
# current user when it is missing. Set KDE_RUNTIME_VERSION to use another one.
#
# Builds are native: the bundle is for the CPU architecture of the machine
# running this script (x86_64 or aarch64).
#
# Output:
#   dist/qt-calc-<arch>.flatpak

set -euo pipefail

cd "$(dirname "${BASH_SOURCE[0]}")"

APP_ID="io.github.wheat32.QtCalc"
MANIFEST="${APP_ID}.yml"
BUILD_MANIFEST=".${APP_ID}.build.yml"   # beside the original: its paths are relative
BUILD_DIR=".flatpak-build"
REPO_DIR=".flatpak-repo"
RUNTIME="org.kde.Platform"
SDK="org.kde.Sdk"
FLATHUB_URL="https://dl.flathub.org/repo/flathub.flatpakrepo"

# -- Color helpers -------------------------------------------------------------
GREEN='\033[0;32m'; RED='\033[0;31m'; NC='\033[0m'
info()    { echo -e "${GREEN}[build-flatpak]${NC} $*"; }
die()     { echo -e "${RED}[build-flatpak] ERROR:${NC} $*" >&2; exit 1; }

# -- Sanity checks -------------------------------------------------------------
for tool in flatpak flatpak-builder; do
    command -v "${tool}" >/dev/null 2>&1 || die "${tool} is not installed"
done

ARCH="$(flatpak --default-arch)"
BUNDLE="dist/qt-calc-${ARCH}.flatpak"

# -- Find and install the KDE runtime ------------------------------------------
flatpak remote-add --user --if-not-exists flathub "${FLATHUB_URL}"

RUNTIME_VERSION="${KDE_RUNTIME_VERSION:-}"
if [[ -z "${RUNTIME_VERSION}" ]]; then
    info "Looking up the newest ${RUNTIME} on Flathub..."
    # "|| true": an empty result is reported by the check below, not by set -e.
    RUNTIME_VERSION=$(flatpak remote-ls --user --runtime --arch="${ARCH}" --columns=ref flathub \
        | sed -n "s|^\(runtime/\)\{0,1\}${RUNTIME}/${ARCH}/||p" \
        | grep -E '^[0-9]+\.[0-9]+$' \
        | sort -V \
        | tail -1) || true
    [[ -n "${RUNTIME_VERSION}" ]] || die "Could not look up the newest ${RUNTIME} on Flathub. Are you online?"
fi
info "Using KDE runtime ${RUNTIME_VERSION} (${ARCH})"

for name in "${RUNTIME}" "${SDK}"; do
    ref="${name}/${ARCH}/${RUNTIME_VERSION}"
    if ! flatpak info "${ref}" >/dev/null 2>&1; then
        info "Installing ${ref}..."
        flatpak install --user --noninteractive flathub "${ref}"
    fi
done

# -- Build ---------------------------------------------------------------------
trap 'rm -f "${BUILD_MANIFEST}"' EXIT
sed "s/^runtime-version:.*/runtime-version: '${RUNTIME_VERSION}'/" "${MANIFEST}" > "${BUILD_MANIFEST}"

info "Building..."
flatpak-builder --user --force-clean --repo="${REPO_DIR}" "${BUILD_DIR}" "${BUILD_MANIFEST}"

# -- Export the bundle ---------------------------------------------------------
# With the runtime's address, so installing the bundle can fetch the runtime.
mkdir -p dist
flatpak build-bundle --runtime-repo="${FLATHUB_URL}" "${REPO_DIR}" "${BUNDLE}" "${APP_ID}"
info "Done: ${BUNDLE}"

# -- Optional install ----------------------------------------------------------
if [[ "${1:-}" == "--install" ]]; then
    flatpak install --user --noninteractive --reinstall "${BUNDLE}"
    info "Start it with: flatpak run ${APP_ID}"
fi
