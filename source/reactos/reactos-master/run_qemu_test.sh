#!/bin/sh
# ReactOS NT10/AMD64 Release 2.1 — Module 0 QEMU harness.
# Update author/provenance: Liandro Lopes.
# This script does not install QEMU, modify the host, or enable real hardware.

set -u

usage()
{
    echo "Usage: $0 [--mode boot|nvme|xhci] /path/to/bootcd.iso" >&2
    echo "Environment: QEMU_BIN QEMU_ACCEL QEMU_MEMORY QEMU_SMP QEMU_TIMEOUT" >&2
    echo "            QEMU_NVME_IMAGE QEMU_LOG QEMU_STATUS_FILE QEMU_EXTRA_ARGS" >&2
    echo "A PASS requires the serial marker REACTOS_SMOKE_PASS in the QEMU log." >&2
}

MODE=boot
ISO=

while [ "$#" -gt 0 ]; do
    case "$1" in
        --mode)
            if [ "$#" -lt 2 ]; then
                usage
                exit 64
            fi
            MODE=$2
            shift 2
            ;;
        --help|-h)
            usage
            exit 0
            ;;
        --*)
            echo "ERROR: unknown option: $1" >&2
            usage
            exit 64
            ;;
        *)
            if [ -n "$ISO" ]; then
                echo "ERROR: only one ISO path is allowed" >&2
                usage
                exit 64
            fi
            ISO=$1
            shift
            ;;
    esac
done

case "$MODE" in
    boot|nvme|xhci) ;;
    *)
        echo "ERROR: invalid mode: $MODE" >&2
        usage
        exit 64
        ;;
esac

if [ -z "$ISO" ]; then
    usage
    exit 64
fi

QEMU_BIN=${QEMU_BIN:-qemu-system-x86_64}
QEMU_ACCEL=${QEMU_ACCEL:-tcg}
QEMU_MEMORY=${QEMU_MEMORY:-1024}
QEMU_SMP=${QEMU_SMP:-2}
QEMU_TIMEOUT=${QEMU_TIMEOUT:-30s}
QEMU_NVME_IMAGE=${QEMU_NVME_IMAGE:-}
QEMU_LOG=${QEMU_LOG:-${ISO}.qemu-${MODE}.log}
QEMU_STATUS_FILE=${QEMU_STATUS_FILE:-${ISO}.qemu-${MODE}.status}

write_status()
{
    printf '%s\n' "$1" > "$QEMU_STATUS_FILE"
}

if [ ! -f "$ISO" ]; then
    echo "ERROR: ISO not found: $ISO" >&2
    write_status FAIL_ISO_MISSING
    exit 66
fi

if ! command -v "$QEMU_BIN" >/dev/null 2>&1; then
    echo "NOT_RUN: $QEMU_BIN is not installed; smoke test was not executed." >&2
    write_status NOT_RUN_QEMU_MISSING
    exit 77
fi

if [ "$MODE" = nvme ] && [ -z "$QEMU_NVME_IMAGE" ]; then
    echo "NOT_RUN: QEMU_NVME_IMAGE is required for --mode nvme." >&2
    write_status NOT_RUN_NVME_IMAGE_MISSING
    exit 77
fi

if [ "$MODE" = nvme ] && [ ! -f "$QEMU_NVME_IMAGE" ]; then
    echo "ERROR: NVMe image not found: $QEMU_NVME_IMAGE" >&2
    write_status FAIL_NVME_IMAGE_MISSING
    exit 66
fi

# Build an operator-controlled QEMU command without eval. QEMU_EXTRA_ARGS is
# intentionally word-split; do not populate it from untrusted input.
set -- "$QEMU_BIN" \
    -machine "q35,accel=$QEMU_ACCEL" \
    -m "$QEMU_MEMORY" \
    -smp "$QEMU_SMP" \
    -boot order=d,menu=on \
    -cdrom "$ISO" \
    -display none \
    -monitor none \
    -serial stdio \
    -no-reboot

case "$MODE" in
    nvme)
        set -- "$@" \
            -drive "file=$QEMU_NVME_IMAGE,if=none,format=raw,id=nvme0" \
            -device nvme,drive=nvme0,serial=ROS21NVME
        ;;
    xhci)
        set -- "$@" \
            -device qemu-xhci,id=xhci \
            -device usb-kbd,bus=xhci.0 \
            -device usb-mouse,bus=xhci.0
        ;;
esac

# shellcheck disable=SC2086
set -- "$@" ${QEMU_EXTRA_ARGS:-}

: > "$QEMU_LOG"
printf 'mode=%s\n' "$MODE" > "$QEMU_STATUS_FILE"
printf 'command=%s\n' "$*" >> "$QEMU_STATUS_FILE"

set +e
(timeout --signal=TERM --kill-after=5s "$QEMU_TIMEOUT" "$@") > "$QEMU_LOG" 2>&1
RC=$?
set -e

if grep -Fq 'REACTOS_SMOKE_PASS' "$QEMU_LOG"; then
    echo "PASS: serial smoke marker found; log: $QEMU_LOG"
    write_status PASS
    exit 0
fi

if [ "$RC" -eq 124 ]; then
    echo "NOT_RUN: QEMU reached timeout without REACTOS_SMOKE_PASS; log: $QEMU_LOG" >&2
    write_status NOT_RUN_NO_PASS_MARKER
    exit 77
fi

if [ "$RC" -eq 0 ]; then
    echo "NOT_RUN: QEMU exited without REACTOS_SMOKE_PASS; log: $QEMU_LOG" >&2
    write_status NOT_RUN_NO_PASS_MARKER
    exit 77
fi

echo "FAIL: QEMU exited with status $RC; log: $QEMU_LOG" >&2
write_status FAIL_QEMU_EXIT
exit "$RC"
