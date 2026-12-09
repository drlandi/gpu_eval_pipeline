#!/usr/bin/env bash
# Push a Kaggle kernel, wait for it to finish and download its output.
# Usage: run_kernel.sh <kernel_folder> <owner/slug>
set -euo pipefail

folder="$1"
kernel="$2"
poll_seconds="${POLL_SECONDS:-30}"
max_polls="${MAX_POLLS:-40}"

push_log="$(kaggle kernels push -p "$folder" --accelerator NvidiaTeslaT4 -t "${KERNEL_TIMEOUT:-600}")"
echo "$push_log"
# The CLI can report a push error and still exit with code 0.
if ! grep -q "successfully pushed" <<<"$push_log"; then
    echo "Push failed" >&2
    exit 1
fi

for ((i = 1; i <= max_polls; i++)); do
    sleep "$poll_seconds"
    status="$(kaggle kernels status "$kernel")"
    echo "$status"
    case "$status" in
        *COMPLETE*)
            kaggle kernels output "$kernel" -p output
            exit 0
            ;;
        *ERROR* | *CANCEL*)
            kaggle kernels output "$kernel" -p output || true
            echo "--- end of the Kaggle log ---"
            tail -c 6000 output/*.log || true
            exit 1
            ;;
    esac
done

echo "Timed out waiting for $kernel" >&2
exit 1
