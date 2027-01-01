#!/bin/sh
# Reversible /tmp bind-mount patcher for TSU on Tesla Atom MCU2 2026.300.12
# Handles shared binaries: libQtCarVAPI.so.1.0.0, libQtCarUtils.so.1.0.0, ChromiumWebAppAdapter.
# Uses atomic new-inode staging (NEVER overwrites a live mmapped .so in-place -> zero SIGBUS!).
# Zero rootfs writes, strict MD5 fail-closed check, P-gear safety interlock.
# Usage: sh tsu_file_patches.sh sync <cheyu> <auto_shift> <ap_speed> <fsd_base> <fsd_park> <fsd_das> <tls> <sentry> <anti_reboot> [summon_1000m]
#        sh tsu_file_patches.sh revert

set -u

PATCH_DIR="/tmp/TSU/patched"
LOCK_DIR="/tmp/TSU/.file_patches.lock"

VAPI_ORIG="/usr/tesla/UI/lib/libQtCarVAPI.so.1.0.0"
VAPI_ORIG_MD5="39903c005b8d3f203aeb22d966e9e33d"

UTILS_ORIG="/usr/tesla/UI/lib/libQtCarUtils.so.1.0.0"
UTILS_ORIG_MD5="b49f69080ce3b5b179506e5b44307e34"

CHRM_ORIG="/usr/tesla/UI/bin/ChromiumWebAppAdapter"
CHRM_ORIG_MD5="50eb2a26317b9774ac871244bff22aea"

md5_of() { md5sum "$1" 2>/dev/null | awk '{print $1}'; }

check_park_gear() {
    g=$(/usr/local/bin/lv VAPI_gear 2>/dev/null | tr '[:lower:]' '[:upper:]')
    case "$g" in
        *DRIVE*|*REVERSE*|*NEUTRAL*)
            echo "[tsu_file_patches] BLOCKED: vehicle gear is '$g' (must be in PARK)" >&2
            exit 1
            ;;
    esac
}

patch_bytes() {
    file="$1"
    offset="$2"
    bytes="$3"
    printf "$bytes" | dd of="$file" bs=1 seek="$offset" conv=notrunc 2>/dev/null
}

acquire_lock() {
    mkdir -p /tmp/TSU
    i=0
    while ! mkdir "$LOCK_DIR" 2>/dev/null; do
        sleep 0.2
        i=$((i + 1))
        [ "$i" -ge 50 ] && { rmdir "$LOCK_DIR" 2>/dev/null || true; break; }
    done
    trap 'rmdir "$LOCK_DIR" 2>/dev/null || true' EXIT INT TERM
}

revert_all() {
    acquire_lock
    for tgt in "$VAPI_ORIG" "$UTILS_ORIG" "$CHRM_ORIG"; do
        if grep -q " $tgt " /proc/mounts 2>/dev/null; then
            umount -l "$tgt" 2>/dev/null || true
        fi
    done
    rm -rf "$PATCH_DIR"
    echo "[tsu_file_patches] REVERTED all /tmp bind mounts to 100% factory"
}

sync_patches() {
    acquire_lock
    cheyu="${1:-0}"
    auto_shift="${2:-0}"
    ap_speed="${3:-0}"
    fsd_base="${4:-0}"
    fsd_park="${5:-0}"
    fsd_das="${6:-0}"
    tls="${7:-0}"
    sentry="${8:-0}"
    anti_reboot="${9:-0}"
    summon_1000m="${10:-0}"

    mkdir -p "$PATCH_DIR"
    chmod 755 "$PATCH_DIR" 2>/dev/null || true
    GEN="$$.$(date +%s 2>/dev/null || echo 1)"

    # --- 1. libQtCarUtils.so.1.0.0 (全进程 QtCar 防重启补丁: CarConfigChangeProcessRestarter) ---
    if [ "$anti_reboot" = "1" ]; then
        check_park_gear
        if ! grep -q " $UTILS_ORIG " /proc/mounts 2>/dev/null; then
            cur=$(md5_of "$UTILS_ORIG")
            if [ "$cur" != "$UTILS_ORIG_MD5" ]; then
                echo "[tsu_file_patches] ERROR: libQtCarUtils md5=$cur != $UTILS_ORIG_MD5 (fail-closed)" >&2
            else
                UTILS_NEW="$PATCH_DIR/libQtCarUtils.$GEN.so"
                cp "$UTILS_ORIG" "$UTILS_NEW" && chmod 755 "$UTILS_NEW"
                # CarConfigChangeProcessRestarter::restartProcess() @ fo=4675296: 41 57 41 56 -> c3 90 90 90
                patch_bytes "$UTILS_NEW" 4675296 '\xc3\x90\x90\x90'
                mount --bind "$UTILS_NEW" "$UTILS_ORIG" || echo "[tsu_file_patches] WARN: mount libQtCarUtils failed" >&2
                for old in "$PATCH_DIR"/libQtCarUtils.*.so; do
                    [ "$old" != "$UTILS_NEW" ] && rm -f "$old" 2>/dev/null || true
                done
                echo "[tsu_file_patches] APPLIED libQtCarUtils (anti_reboot=1)"
            fi
        fi
    else
        if grep -q " $UTILS_ORIG " /proc/mounts 2>/dev/null; then
            umount -l "$UTILS_ORIG" 2>/dev/null || true
            rm -f "$PATCH_DIR"/libQtCarUtils.*.so 2>/dev/null || true
            echo "[tsu_file_patches] REVERTED libQtCarUtils"
        fi
    fi

    # --- 2. ChromiumWebAppAdapter (车鱼视听放行) ---
    if [ "$cheyu" = "1" ]; then
        check_park_gear
        if ! grep -q " $CHRM_ORIG " /proc/mounts 2>/dev/null; then
            cur=$(md5_of "$CHRM_ORIG")
            if [ "$cur" != "$CHRM_ORIG_MD5" ]; then
                echo "[tsu_file_patches] ERROR: ChromiumWebAppAdapter md5=$cur != $CHRM_ORIG_MD5 (fail-closed)" >&2
            else
                CHRM_NEW="$PATCH_DIR/ChromiumWebAppAdapter.$GEN"
                cp "$CHRM_ORIG" "$CHRM_NEW" && chmod 755 "$CHRM_NEW"
                patch_bytes "$CHRM_NEW" 4402925 '\x40\xb6\x01\x90'
                mount --bind "$CHRM_NEW" "$CHRM_ORIG" || echo "[tsu_file_patches] WARN: mount ChromiumWebAppAdapter failed" >&2
                for old in "$PATCH_DIR"/ChromiumWebAppAdapter.*; do
                    [ "$old" != "$CHRM_NEW" ] && rm -f "$old" 2>/dev/null || true
                done
                echo "[tsu_file_patches] APPLIED ChromiumWebAppAdapter (cheyu_drive=1)"
            fi
        fi
    else
        if grep -q " $CHRM_ORIG " /proc/mounts 2>/dev/null; then
            umount -l "$CHRM_ORIG" 2>/dev/null || true
            rm -f "$PATCH_DIR"/ChromiumWebAppAdapter.* 2>/dev/null || true
            echo "[tsu_file_patches] REVERTED ChromiumWebAppAdapter"
        fi
    fi

    # --- 3. libQtCarVAPI.so.1.0.0 (auto_shift / ap_speed / fsd / tls / sentry) ---
    need_vapi=0
    [ "$auto_shift" = "1" ] && need_vapi=1
    [ "$ap_speed" = "1" ] && need_vapi=1
    [ "$fsd_base" = "1" ] && need_vapi=1
    [ "$fsd_park" = "1" ] && need_vapi=1
    [ "$fsd_das" = "1" ] && need_vapi=1
    [ "$tls" = "1" ] && need_vapi=1
    [ "$sentry" = "1" ] && need_vapi=1
    [ "$summon_1000m" = "1" ] && need_vapi=1

    if [ "$need_vapi" = "1" ]; then
        check_park_gear
        if grep -q " $VAPI_ORIG " /proc/mounts 2>/dev/null; then
            umount -l "$VAPI_ORIG" 2>/dev/null || true
        fi
        cur=$(md5_of "$VAPI_ORIG")
        if [ "$cur" != "$VAPI_ORIG_MD5" ]; then
            echo "[tsu_file_patches] ERROR: libQtCarVAPI md5=$cur != $VAPI_ORIG_MD5 (fail-closed)" >&2
            exit 1
        fi
        VAPI_NEW="$PATCH_DIR/libQtCarVAPI.$GEN.so"
        cp "$VAPI_ORIG" "$VAPI_NEW" || exit 1
        chmod 755 "$VAPI_NEW"

        if [ "$auto_shift" = "1" ]; then
            patch_bytes "$VAPI_NEW" 7213792 '\xb0\x01\xc3\x90'
            patch_bytes "$VAPI_NEW" 7213840 '\xb0\x01\xc3\x90'
        fi
        if [ "$ap_speed" = "1" ]; then
            patch_bytes "$VAPI_NEW" 7498976 '\x83\xc8\x80'
            patch_bytes "$VAPI_NEW" 7500055 '\x31\xc0\x90'
        fi
        if [ "$fsd_base" = "1" ]; then
            for off in 7334576 7321360 7343776 7213456 7343280 7567760; do
                patch_bytes "$VAPI_NEW" "$off" '\xb0\x01\xc3\x90\x90'
            done
        fi
        if [ "$fsd_park" = "1" ]; then
            for off in 7210640 7342704 7343120 7342960 7569008; do
                patch_bytes "$VAPI_NEW" "$off" '\xb0\x01\xc3\x90\x90'
            done
        fi
        if [ "$fsd_das" = "1" ]; then
            patch_bytes "$VAPI_NEW" 7567888 '\xb0\x01\xc3\x90\x90'
        fi
        if [ "$tls" = "1" ]; then
            for off in 7337488 7337824 7308192 7218720 7218352; do
                patch_bytes "$VAPI_NEW" "$off" '\xb0\x01\xc3\x90'
            done
        fi
        if [ "$sentry" = "1" ]; then
            # Full 7 remote/summon webcam VehicleUtils functions in Atom 2026.300.12 libQtCarVAPI:
            # hasMobileDashcamViewer(7220560) mobileDashcamViewerEnabled(7220688) hasWebcamFeature(7264512)
            # hasWebcamLocale(7263328) hasWebcamCapabilities(7264112) webcamEnabled(7264688) webcamSupportsSummon(7264256)
            for off in 7220560 7220688 7264512 7263328 7264112 7264688 7264256; do
                patch_bytes "$VAPI_NEW" "$off" '\xb8\x01\x00\x00\x00\xc3'
            done
        fi
        if [ "$summon_1000m" = "1" ]; then
            # PhoneLocationStatusMessage::assembleMessage() @ va=0x733eb0 fo=7548592 (206B pure x86-64 Goldmont, 0 AVX):
            # Syncs DAS phone proximity coordinate to vehicle's own LOC_estimatedLat/Lon (CN) or LOC_geoLat/Lon + 3.0m accuracy,
            # bypassing DAS 15m ASS proximity leash & underground garage GPS drift while keeping SummonGoalMessage untouched.
            patch_bytes "$VAPI_NEW" 7548592 '\x41\x55\x41\x54\x53\x49\x89\xfc\xe8\x13\x2b\xe4\xff\x84\xc0\x74\x35\xf3\x0f\x10\x05\xb3\x14\xdc\xff\x48\x8b\x35\x90\x56\x58\x00\x4c\x89\xe7\xe8\x38\x19\xe4\xff\x41\x89\xc5\xf3\x0f\x10\x05\x99\x14\xdc\xff\x48\x8b\x35\x7e\x56\x58\x00\x4c\x89\xe7\xe8\x1e\x19\xe4\xff\x89\xc3\xeb\x33\xf3\x0f\x10\x05\x7e\x14\xdc\xff\x48\x8b\x35\x4b\x52\x58\x00\x4c\x89\xe7\xe8\x03\x19\xe4\xff\x41\x89\xc5\xf3\x0f\x10\x05\x64\x14\xdc\xff\x48\x8b\x35\x39\x52\x58\x00\x4c\x89\xe7\xe8\xe9\x18\xe4\xff\x89\xc3\xb8\x06\x00\x00\x00\x66\x45\x89\xac\x24\x88\x00\x00\x00\x89\xda\x41\xc1\xfd\x10\x41\x81\xe5\xff\x0f\x00\x00\xc1\xe2\x0c\x44\x09\xea\x66\x41\x89\x94\x24\x8a\x00\x00\x00\x89\xda\xc1\xfb\x14\x81\xe3\xff\x01\x00\x00\xc1\xe0\x09\xc1\xfa\x04\x09\xd8\x66\x41\x89\x84\x24\x8e\x00\x00\x00\x66\x41\x89\x94\x24\x8c\x00\x00\x00\x5b\x41\x5c\x41\x5d\xc3'
        fi

        mount --bind "$VAPI_NEW" "$VAPI_ORIG" || exit 1
        for old in "$PATCH_DIR"/libQtCarVAPI.*.so; do
            [ "$old" != "$VAPI_NEW" ] && rm -f "$old" 2>/dev/null || true
        done
        echo "[tsu_file_patches] APPLIED libQtCarVAPI (ashift=$auto_shift apspd=$ap_speed fsd=$fsd_base/$fsd_park/$fsd_das tls=$tls sentry=$sentry summon=$summon_1000m)"
    else
        if grep -q " $VAPI_ORIG " /proc/mounts 2>/dev/null; then
            umount -l "$VAPI_ORIG" 2>/dev/null || true
            rm -f "$PATCH_DIR"/libQtCarVAPI.*.so 2>/dev/null || true
            echo "[tsu_file_patches] REVERTED libQtCarVAPI"
        fi
    fi
}

case "${1:-status}" in
    sync)
        shift
        sync_patches "$@"
        ;;
    revert)
        revert_all
        ;;
    status)
        echo "utils_mounted=$(grep -q " $UTILS_ORIG " /proc/mounts && echo 1 || echo 0)"
        echo "vapi_mounted=$(grep -q " $VAPI_ORIG " /proc/mounts && echo 1 || echo 0)"
        echo "chrm_mounted=$(grep -q " $CHRM_ORIG " /proc/mounts && echo 1 || echo 0)"
        ;;
    *)
        echo "Usage: $0 sync <cheyu> <auto_shift> <ap_speed> <fsd_base> <fsd_park> <fsd_das> <tls> <sentry> <anti_reboot> | revert | status" >&2
        exit 2
        ;;
esac
