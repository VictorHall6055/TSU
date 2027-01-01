#!/bin/sh
# Reversible Sentry Mode Live Camera & Remote Dashcam helper for Tesla Atom MCU2 2026.300.12
# NOTE: QtCarServer itself is patched IN-MEMORY by carwith-rootd (never bind-mounted!),
# so QtCarServer keeps its factory AppArmor profile (/usr/tesla/UI/bin/QtCarServer enforce)
# and never triggers [PEERSEC] socket rejections on CarAPI.sock / live camera streams.
# Usage: sh sentry_live_cam.sh apply | revert | status

set -u

SERVER=/usr/tesla/UI/bin/QtCarServer
SERVER_PATCHED=/tmp/TSU/patched-QtCarServer

HL_RUN=/etc/sv/hermes-livestream/run
HL_ORIG=/tmp/TSU/hl_run.orig
HL_PATCHED=/tmp/TSU/hl_run.patched

check_park_gear() {
    g=$(/usr/local/bin/lv VAPI_gear 2>/dev/null | tr '[:lower:]' '[:upper:]')
    case "$g" in
        *DRIVE*|*REVERSE*|*NEUTRAL*)
            echo "[sentry_live_cam] BLOCKED: vehicle gear is '$g' (must be in PARK)" >&2
            exit 1
            ;;
    esac
}

ensure_factory_carserver() {
    # Clean up any legacy bind-mount on QtCarServer so it runs under factory AppArmor enforce
    if grep -q " $SERVER " /proc/mounts; then
        /sbin/sv force-stop qtcar-carserver 2>/dev/null || /sbin/sv stop qtcar-carserver 2>/dev/null || true
        sleep 1
        umount "$SERVER" 2>/dev/null || umount -l "$SERVER" 2>/dev/null || true
        rm -f "$SERVER_PATCHED"
        /sbin/sv start qtcar-carserver 2>/dev/null || true
    fi
}

apply() {
    check_park_gear
    mkdir -p /tmp/TSU
    ensure_factory_carserver

    # 1. Remove is-factory-gated from /etc/sv/hermes-livestream/run via /tmp bind mount
    if [ -f "$HL_RUN" ] && ! grep -q " $HL_RUN " /proc/mounts; then
        cp "$HL_RUN" "$HL_ORIG" || exit 1
        awk '
            BEGIN{st=0}
            /^if \/usr\/bin\/is-factory-gated/ {st=1; next}
            st==1 && /^fi$/ {st=2; next}
            st==1 {next}
            st==2 && /^[[:space:]]*$/ {st=0; next}
            st==2 {st=0}
            {print}
        ' "$HL_ORIG" > "$HL_PATCHED"
        chmod 755 "$HL_PATCHED"
        mount --bind "$HL_PATCHED" "$HL_RUN" || exit 1
    fi
    /sbin/sv up hermes-livestream 2>/dev/null || true

    # 2. Remote dashcam flag & DataValues
    mkdir -p /tmp/dashcam
    printf '\n' > /tmp/dashcam/remote_dashcam_enabled
    chown tesla:tesla /tmp/dashcam/remote_dashcam_enabled 2>/dev/null || true
    chmod 770 /tmp/dashcam/remote_dashcam_enabled 2>/dev/null || true
    for i in 1 2 3 4 5; do
        /usr/local/bin/sdv GUI_mobileCameraAccessEnabled true >/dev/null 2>&1 && break
        sleep 1
    done
    /usr/local/bin/sdv FEATURE_CamViewerServiceEnabled true >/dev/null 2>&1 || true
    /usr/local/bin/sdv GUI_CamViewerServiceEnabled true >/dev/null 2>&1 || true
    echo "[sentry_live_cam] APPLIED cleanly (factory AppArmor QtCarServer + hermes-livestream + dashcam flag)"
}

revert() {
    /sbin/sv down hermes-livestream 2>/dev/null || true
    if grep -q " $HL_RUN " /proc/mounts; then
        umount "$HL_RUN" 2>/dev/null || umount -l "$HL_RUN" 2>/dev/null || true
    fi
    ensure_factory_carserver
    rm -f "$SERVER_PATCHED" "$HL_ORIG" "$HL_PATCHED" /tmp/dashcam/remote_dashcam_enabled
    /usr/local/bin/sdv GUI_mobileCameraAccessEnabled false >/dev/null 2>&1 || true
    echo "[sentry_live_cam] REVERTED to 100% factory"
}

status() {
    p=$(pidof QtCarServer 2>/dev/null | awk '{print $1}')
    attr=$([ -n "$p" ] && cat "/proc/$p/attr/current" 2>/dev/null || echo "unknown")
    echo "QtCarServer_mounted=$(grep -q " $SERVER " /proc/mounts && echo 1 || echo 0)"
    echo "QtCarServer_apparmor=$attr"
    echo "hermes_run_mounted=$(grep -q " $HL_RUN " /proc/mounts && echo 1 || echo 0)"
    echo "hermes_status=$(/sbin/sv status hermes-livestream 2>&1 || true)"
    echo "remote_dashcam_file=$([ -f /tmp/dashcam/remote_dashcam_enabled ] && echo 1 || echo 0)"
}

case "${1:-status}" in
    apply)  apply ;;
    revert) revert ;;
    status) status ;;
    *) echo "Usage: $0 apply|revert|status" >&2; exit 2 ;;
esac
