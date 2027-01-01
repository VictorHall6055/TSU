#!/bin/sh
# TSU Safe Persistence Bootloader on Tesla MCU2 (Atom 2026.300.12)
# Stored on /opt/games/var/TSU/ (noexec); extracts & executes purely in /tmp/TSU/
# Zero rootfs writes, zero dm-verity changes, fail-closed on GNU Build IDs, 2-strike circuit breaker.

set -u

PERSIST_DIR="${TSU_PERSIST_DIR:-/opt/games/var/TSU}"
STAGE_DIR="/tmp/TSU"
TARBALL="$PERSIST_DIR/tsu-2.0.0.tar.gz"
LOG_FILE="/tmp/tsu-boot.log"

log() {
    printf '[%s] [tsu-boot] %s\n' "$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || echo boot)" "$*" >> "$LOG_FILE"
    printf '[tsu-boot] %s\n' "$*"
}

if [ ! -f "$TARBALL" ]; then
    log "ERROR: missing release tarball $TARBALL"
    exit 1
fi

if [ -f "$PERSIST_DIR/tsu-2.0.0.tar.gz.sha256" ] && command -v sha256sum >/dev/null 2>&1; then
    want=$(awk '{print $1}' "$PERSIST_DIR/tsu-2.0.0.tar.gz.sha256")
    got=$(sha256sum "$TARBALL" | awk '{print $1}')
    if [ -n "$want" ] && [ "$want" != "$got" ]; then
        log "ERROR: tarball SHA-256 mismatch (want=$want got=$got) -> aborting fail-closed"
        exit 1
    fi
fi

# Wait up to 120s for QtCar and X11 (:0.0) to become ready after reboot
i=0
while [ "$i" -lt 120 ]; do
    if pidof QtCar >/dev/null 2>&1 && [ -e /tmp/.X11-unix/X0 ]; then
        break
    fi
    sleep 1
    i=$((i + 1))
done
if ! pidof QtCar >/dev/null 2>&1; then
    log "ERROR: QtCar not running after 120s -> aborting"
    exit 1
fi

# Ensure QtCar has finished CenterDisplay init (wait until process age >= 25s on cold boot)
qpid=$(pidof QtCar 2>/dev/null | awk '{print $1}')
if [ -n "$qpid" ] && [ -r "/proc/$qpid/stat" ] && [ -r /proc/uptime ]; then
    up_s=$(awk '{print int($1)}' /proc/uptime 2>/dev/null)
    st_ticks=$(awk '{print $22}' "/proc/$qpid/stat" 2>/dev/null)
    if [ -n "$up_s" ] && [ -n "$st_ticks" ]; then
        age_s=$((up_s - st_ticks / 100))
        if [ "$age_s" -lt 25 ]; then
            wait_s=$((25 - age_s))
            [ "$wait_s" -gt 25 ] && wait_s=25
            log "QtCar pid=$qpid age=${age_s}s (<25s); waiting ${wait_s}s for CenterDisplay init..."
            sleep "$wait_s"
        fi
    fi
fi

if pidof carwith-rootd >/dev/null 2>&1; then
    log "TSU supervisor already running -> nothing to do"
    exit 0
fi

mkdir -p /tmp
rm -rf "$STAGE_DIR"
tar -xzf "$TARBALL" -C /tmp || {
    log "ERROR: tar extract failed"
    exit 1
}

if [ -f "$PERSIST_DIR/settings.conf" ]; then
    cp -f "$PERSIST_DIR/settings.conf" "$STAGE_DIR/settings.conf"
    log "Restored persisted settings.conf"
fi
if [ -d "$PERSIST_DIR/link_state" ]; then
    mkdir -p "$STAGE_DIR/link_state"
    cp -af "$PERSIST_DIR/link_state/." "$STAGE_DIR/link_state/" 2>/dev/null || true
    log "Restored persisted link_state pairing keys"
fi

sh "$STAGE_DIR/scripts/deploy.sh" >> "$LOG_FILE" 2>&1
rc=$?
log "deploy.sh exited rc=$rc"

if [ "$rc" -eq 0 ] && [ -f "$STAGE_DIR/settings.conf" ]; then
    cfg_val() { awk -F= -v k="$1" '$1==k{v=$2} END{print v+0}' "$STAGE_DIR/settings.conf" 2>/dev/null; }
    s_sentry=$(cfg_val sentry_live_cam)
    s_cheyu=$(cfg_val cheyu_drive)
    s_ashift=$(cfg_val auto_shift)
    s_apspeed=$(cfg_val ap_speed_limit)
    s_fsd=$(cfg_val fsd_ctrl_master)
    s_fsd_park=$(cfg_val fsd_park_panel)
    s_fsd_das=$(cfg_val fsd_das_force)
    s_tls=$(cfg_val tls_master)
    s_antireb=$(cfg_val qtcar_anti_reboot)
    s_summon=$(cfg_val summon_1000m)

    if [ "$s_sentry" = "1" ] && [ -f "$STAGE_DIR/scripts/sentry_live_cam.sh" ]; then
        log "Restoring sentry_live_cam=1..."
        sh "$STAGE_DIR/scripts/sentry_live_cam.sh" apply >> "$LOG_FILE" 2>&1 || true
    fi
    if [ "$s_cheyu" = "1" ] || [ "$s_ashift" = "1" ] || [ "$s_apspeed" = "1" ] || [ "$s_fsd" = "1" ] || [ "$s_fsd_park" = "1" ] || [ "$s_fsd_das" = "1" ] || [ "$s_tls" = "1" ] || [ "$s_sentry" = "1" ] || [ "$s_antireb" = "1" ] || [ "$s_summon" = "1" ]; then
        if [ -f "$STAGE_DIR/scripts/tsu_file_patches.sh" ]; then
            log "Restoring VAPI/Utils/Chromium file patches..."
            sh "$STAGE_DIR/scripts/tsu_file_patches.sh" sync "$s_cheyu" "$s_ashift" "$s_apspeed" "$s_fsd" "$s_fsd_park" "$s_fsd_das" "$s_tls" "$s_sentry" "$s_antireb" "$s_summon" >> "$LOG_FILE" 2>&1 || true
            # If VAPI was bind-mounted while in Park, restart qtcar-vehicle once so it loads patched libQtCarVAPI
            if grep -q " /usr/tesla/UI/lib/libQtCarVAPI.so.1.0.0 " /proc/mounts 2>/dev/null; then
                if ! /usr/local/bin/lv VAPI_gear 2>/dev/null | grep -qiE 'DRIVE|REVERSE|NEUTRAL'; then
                    log "Restarting qtcar-vehicle in Park to activate patched libQtCarVAPI..."
                    /sbin/sv restart qtcar-vehicle >> "$LOG_FILE" 2>&1 || true
                fi
            fi
        fi
    fi

    if [ -f "$STAGE_DIR/scripts/browser_boost.sh" ]; then
        b_tier=$(awk -F= '/^browser_mem_tier=/{v=$2} END{print (v==""?1:v)}' "$STAGE_DIR/settings.conf")
        b_scale=$(cfg_val browser_boost)
        b_cache=$(cfg_val browser_cache_boost)
        b_adblk=$(cfg_val browser_adblock)
        if [ "$b_tier" != "1" ] || [ "$b_scale" = "1" ] || [ "$b_cache" = "1" ] || [ "$b_adblk" = "1" ]; then
            log "Restoring browser_boost sync $b_tier $b_scale $b_cache $b_adblk..."
            sh "$STAGE_DIR/scripts/browser_boost.sh" sync "$b_tier" "$b_scale" "$b_cache" "$b_adblk" >> "$LOG_FILE" 2>&1 || true
        fi
    fi
fi

# Background lightweight sync of settings.conf & pairing keys every 30s
(
    while pidof carwith-rootd >/dev/null 2>&1; do
        sleep 30
        if [ -f "$STAGE_DIR/settings.conf" ]; then
            if ! cmp -s "$STAGE_DIR/settings.conf" "$PERSIST_DIR/settings.conf" 2>/dev/null; then
                cp -f "$STAGE_DIR/settings.conf" "$PERSIST_DIR/settings.conf.tmp" 2>/dev/null && \
                mv -f "$PERSIST_DIR/settings.conf.tmp" "$PERSIST_DIR/settings.conf" 2>/dev/null || true
            fi
        fi
        if [ -d "$STAGE_DIR/link_state" ]; then
            mkdir -p "$PERSIST_DIR/link_state" 2>/dev/null || true
            cp -af "$STAGE_DIR/link_state/." "$PERSIST_DIR/link_state/" 2>/dev/null || true
        fi
    done
) >/dev/null 2>&1 </dev/null &

exit "$rc"
