#!/bin/sh
# install.sh
# Installs Calculator for the current user, with a start menu entry:
#
#   curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh
#
# It finds out which distro and processor this is, installs what is missing with
# the distro's package manager (which asks for your password), and then puts in
# place:
#   - the AppImage, which updates itself from within the app
#   - or the Flatpak, where the AppImage cannot run (see MIN_GLIBC below)
#
# Run it again to repair or update the installation. To remove it, keeping the
# settings and the history:
#
#   curl -fsSL https://raw.githubusercontent.com/wheat32/qt-calc/main/install.sh | sh -s -- --uninstall

set -eu

APP_NAME="Calculator"
APP_ID="io.github.wheat32.QtCalc"
RELEASES_URL="https://github.com/wheat32/qt-calc/releases"
# For testing: where the packages are downloaded from.
DOWNLOAD_URL="${QT_CALC_DOWNLOAD_URL:-${RELEASES_URL}/latest/download}"
FLATHUB_URL="https://dl.flathub.org/repo/flathub.flatpakrepo"

# The AppImages are built on Ubuntu 24.04 and need its glibc or a newer one.
MIN_GLIBC="2.39"

BIN_DIR="${HOME}/.local/bin"
DATA_DIR="${XDG_DATA_HOME:-${HOME}/.local/share}"
APP_FILE="${BIN_DIR}/qt-calc"
DESKTOP_FILE="${DATA_DIR}/applications/${APP_ID}.desktop"
ICON_FILE="${DATA_DIR}/icons/hicolor/scalable/apps/${APP_ID}.svg"

WORK_DIR=""
cleanup() {
    if [ -n "${WORK_DIR}" ]; then
        rm -rf "${WORK_DIR}"
    fi
}
trap cleanup EXIT
trap 'exit 1' HUP INT TERM

info() { printf '%s\n' "$*"; }
die() {
    printf '\nError: %s\n' "$*" >&2
    exit 1
}
has() { command -v "$1" >/dev/null 2>&1; }

# -- What is this computer? ----------------------------------------------------
detect_system() {
    DISTRO_ID=""
    DISTRO_LIKE=""
    DISTRO_NAME="Linux"
    if [ -r /etc/os-release ]; then
        # In a shell of its own: the file sets names like VERSION too.
        DISTRO_ID=$(. /etc/os-release && printf '%s' "${ID:-}")
        DISTRO_LIKE=$(. /etc/os-release && printf '%s' "${ID_LIKE:-}")
        DISTRO_NAME=$(. /etc/os-release && printf '%s' "${PRETTY_NAME:-${NAME:-Linux}}")
    fi

    case "$(uname -m)" in
        x86_64 | amd64)
            ARCH="x86_64"
            ;;
        aarch64 | arm64)
            ARCH="aarch64"
            ;;
        *)
            die "${APP_NAME} is not available for this processor ($(uname -m)), only for x86_64 and ARM64."
            ;;
    esac

    # The distro's family decides on the package manager. Distros that are not
    # named here say which one they are based on.
    FAMILY="unknown"
    for id in ${DISTRO_ID} ${DISTRO_LIKE}; do
        case "${id}" in
            debian | ubuntu)
                FAMILY="debian"
                ;;
            fedora | rhel | centos)
                FAMILY="fedora"
                ;;
            suse | opensuse*)
                FAMILY="suse"
                ;;
            arch)
                FAMILY="arch"
                ;;
            nixos | alpine | void | gentoo | solus)
                FAMILY="${id}"
                ;;
            *)
                continue
                ;;
        esac
        break
    done
    info "Found ${DISTRO_NAME} (${ARCH})."
}

# Whether version $1 is $2 or newer.
version_at_least() {
    [ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -n 1)" = "$2" ]
}

can_run_appimage() {
    # NixOS runs it with libraries of its own.
    [ "${FAMILY}" != "nixos" ] || return 0
    # "glibc 2.41"; nothing on systems with another C library (Alpine).
    glibc=$(getconf GNU_LIBC_VERSION 2>/dev/null | awk '{print $2}') || glibc=""
    [ -n "${glibc}" ] && version_at_least "${glibc}" "${MIN_GLIBC}"
}

# -- Installing what is missing ------------------------------------------------
as_root() {
    if [ "$(id -u)" -eq 0 ]; then
        "$@"
    elif has sudo; then
        sudo "$@"
    elif has doas; then
        doas "$@"
    elif has pkexec; then
        pkexec "$@"
    else
        return 1
    fi
}

# Installs one of the distro's packages. Nothing here may read the standard
# input: in "curl | sh" that is the rest of this script.
install_package() {
    info "Installing $1, which ${APP_NAME} needs. This may ask for your password."
    installed=0
    if [ -e /run/ostree-booted ] && has rpm-ostree; then
        as_root rpm-ostree install --idempotent --apply-live -y "$1" </dev/null || installed=1
    else
        case "${FAMILY}" in
            debian)
                as_root apt-get update </dev/null && as_root apt-get install -y "$1" </dev/null || installed=1
                ;;
            fedora)
                as_root dnf install -y "$1" </dev/null || installed=1
                ;;
            suse)
                as_root zypper --non-interactive install "$1" </dev/null || installed=1
                ;;
            arch)
                as_root pacman -S --needed --noconfirm "$1" </dev/null || installed=1
                ;;
            alpine)
                as_root apk add "$1" </dev/null || installed=1
                ;;
            void)
                as_root xbps-install -Sy "$1" </dev/null || installed=1
                ;;
            gentoo)
                as_root emerge --noreplace "$1" </dev/null || installed=1
                ;;
            solus)
                as_root eopkg install -y "$1" </dev/null || installed=1
                ;;
            *)
                installed=1
                ;;
        esac
    fi
    [ "${installed}" -eq 0 ] \
        || die "$1 could not be installed. Install it with your distro's package manager, then run this again."
}

# AppImages are mounted with FUSE. Most desktops have it already.
install_fuse() {
    if has fusermount3 || has fusermount; then
        return 0
    fi
    case "${FAMILY}" in
        gentoo)
            install_package "sys-fs/fuse"
            ;;
        solus)
            install_package "fuse"
            ;;
        *)
            install_package "fuse3"
            ;;
    esac
}

# NixOS cannot run AppImages without this.
install_appimage_run() {
    PATH="${PATH}:${HOME}/.nix-profile/bin"
    if has appimage-run; then
        return 0
    fi
    info "Installing appimage-run, which ${APP_NAME} needs on NixOS."
    nix --extra-experimental-features 'nix-command flakes' profile install nixpkgs#appimage-run </dev/null \
        || die "appimage-run could not be installed. Add it to your NixOS configuration, then run this again."
    has appimage-run || die "appimage-run was installed, but cannot be found. Log in again, then run this again."
}

# -- Installing Calculator -----------------------------------------------------
download() {
    info "Downloading $1..."
    if has curl; then
        curl -fL --progress-bar -o "$2" "${DOWNLOAD_URL}/$1" </dev/null
    elif has wget; then
        wget -q -O "$2" "${DOWNLOAD_URL}/$1" </dev/null
    else
        die "Neither curl nor wget is installed."
    fi || die "The download failed. Check your internet connection, or see ${RELEASES_URL}"
}

# Tells the desktop about a new or removed start menu entry. Most notice it by
# themselves, so it does not matter when this is not there.
refresh_menu() {
    touch "${DATA_DIR}/icons/hicolor" 2>/dev/null || true
    if has update-desktop-database; then
        update-desktop-database -q "${DATA_DIR}/applications" 2>/dev/null || true
    fi
}

install_appimage() {
    if [ "${FAMILY}" = "nixos" ]; then
        install_appimage_run
    else
        install_fuse
    fi

    # Beside its final place, so that it is moved there in one step, also while
    # the old version is running.
    mkdir -p "${BIN_DIR}" "$(dirname "${DESKTOP_FILE}")" "$(dirname "${ICON_FILE}")"
    WORK_DIR=$(mktemp -d "${BIN_DIR}/.qt-calc.XXXXXX")
    download "qt-calc-${ARCH}.AppImage" "${WORK_DIR}/qt-calc"
    chmod +x "${WORK_DIR}/qt-calc"

    # The start menu entry and the icon are inside the AppImage. Unpacking works
    # without FUSE, and on NixOS too.
    (
        cd "${WORK_DIR}"
        ./qt-calc --appimage-extract "usr/share/applications/*.desktop" >/dev/null
        ./qt-calc --appimage-extract "usr/share/icons/hicolor/scalable/apps/*.svg" >/dev/null
    ) </dev/null || die "The download is damaged. Run this again."
    entry="${WORK_DIR}/squashfs-root/usr/share/applications/${APP_ID}.desktop"
    icon="${WORK_DIR}/squashfs-root/usr/share/icons/hicolor/scalable/apps/${APP_ID}.svg"
    [ -f "${entry}" ] && [ -f "${icon}" ] || die "The download is damaged. Run this again."

    # Quoted, for a home folder with a space in its name.
    command="\"${APP_FILE}\""
    if [ "${FAMILY}" = "nixos" ]; then
        command="\"$(command -v appimage-run)\" ${command}"
    fi
    awk -v command="${command}" '/^Exec=/ {print "Exec=" command; next} {print}' "${entry}" > "${WORK_DIR}/entry"

    mv -f "${WORK_DIR}/qt-calc" "${APP_FILE}"
    cp "${icon}" "${ICON_FILE}"
    cp "${WORK_DIR}/entry" "${DESKTOP_FILE}"
    refresh_menu

    info ""
    info "${APP_NAME} is installed. You will find it in your start menu."
    info "When there is a new version, an update button appears in the app."
}

install_flatpak() {
    info "The AppImage needs a newer system than this, so the Flatpak is installed instead."
    if ! has flatpak; then
        install_package "flatpak"
    fi
    WORK_DIR=$(mktemp -d)
    download "qt-calc-${ARCH}.flatpak" "${WORK_DIR}/qt-calc.flatpak"
    flatpak remote-add --user --if-not-exists flathub "${FLATHUB_URL}" </dev/null \
        && flatpak install --user --noninteractive --reinstall "${WORK_DIR}/qt-calc.flatpak" </dev/null \
        || die "The Flatpak could not be installed."

    info ""
    info "${APP_NAME} is installed. You will find it in your start menu, maybe only after you log in again."
    info "To update it, run this again."
}

uninstall() {
    kept=""
    for file in "${APP_FILE}" "${DESKTOP_FILE}" "${ICON_FILE}"; do
        if [ -e "${file}" ]; then
            rm -f "${file}"
            kept="${HOME}/.config/QtCalc and ${DATA_DIR}/QtCalc"
        fi
    done
    if [ -n "${kept}" ]; then
        refresh_menu
    fi
    if has flatpak && flatpak info --user "${APP_ID}" >/dev/null 2>&1; then
        flatpak uninstall --user --noninteractive "${APP_ID}" </dev/null
        kept="${kept:+${kept}, and }${HOME}/.var/app/${APP_ID}"
    fi
    if [ -n "${kept}" ]; then
        info "${APP_NAME} is removed. Your settings and history are kept in ${kept}."
    else
        info "${APP_NAME} is not installed."
    fi
}

# In a function that is called last, so that an interrupted download of this
# script does nothing at all.
main() {
    [ "$(uname -s)" = "Linux" ] || die "${APP_NAME} is only available for Linux."
    [ -z "${SUDO_USER:-}" ] || die "Run this without sudo: it installs ${APP_NAME} for your own user."
    case "${1:-}" in
        --uninstall)
            uninstall
            ;;
        "")
            detect_system
            if can_run_appimage; then
                install_appimage
            else
                install_flatpak
            fi
            ;;
        *)
            die "Unknown option: $1 (there is only --uninstall)"
            ;;
    esac
}

main "$@"
