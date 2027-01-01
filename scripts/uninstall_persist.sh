#!/bin/sh
# TSU Complete Reversible Uninstaller on Tesla MCU2 (Atom 2026.300.12)
# 1. Runs runtime /tmp/TSU/scripts/uninstall.sh (stops procs, reverts bind mounts, verifies AppArmor).
# 2. Removes persistent directory /opt/games/var/TSU/.

set -u

PERSIST_DIR="${TSU_PERSIST_DIR:-/opt/games/var/TSU}"
STAGE_DIR="/tmp/TSU"
DRY_RUN=0

for arg in "$@"; do
    case "$arg" in
        --dry-run|-n) DRY_RUN=1 ;;
    esac
done

echo "[tsu-uninstall_persist] Starting full TSU uninstall (dry_run=$DRY_RUN)"

if [ -x "$STAGE_DIR/scripts/uninstall.sh" ]; then
    if [ "$DRY_RUN" -eq 1 ]; then
        sh "$STAGE_DIR/scripts/uninstall.sh" --dry-run
    else
        sh "$STAGE_DIR/scripts/uninstall.sh"
    fi
elif [ -f "$PERSIST_DIR/uninstall.sh" ]; then
    if [ "$DRY_RUN" -eq 1 ]; then
        sh "$PERSIST_DIR/uninstall.sh" --dry-run
    else
        sh "$PERSIST_DIR/uninstall.sh"
    fi
fi

if [ -d "$PERSIST_DIR" ]; then
    case "$PERSIST_DIR" in
        /opt/games/var/TSU*)
            if [ "$DRY_RUN" -eq 1 ]; then
                echo "[dry-run] rm -rf $PERSIST_DIR"
            else
                echo "[tsu-uninstall_persist] Removing persistent dir $PERSIST_DIR"
                rm -rf "$PERSIST_DIR"
            fi
            ;;
        *)
            echo "[tsu-uninstall_persist] SAFETY GUARD: refusing rm -rf on unexpected path $PERSIST_DIR"
            exit 1
            ;;
    esac
fi

echo "[tsu-uninstall_persist] Complete. Factory system restored."
exit 0
