#!/usr/bin/env bash
# build_all.sh - build every project that depends on my_reusable_drivers.
#
# Run this from anywhere before every driver pin bump.
# Exit code 0 means every project built with no "fatal" warnings.
#
# Usage:  ./build_all.sh
# Logs:   build_logs/<project>.log  (add build_logs/ to .gitignore)

set -u

# Always run from the repo root (the folder this script lives in)
cd "$(dirname "$0")" || exit 1

# Every project that must keep building against the current drivers.
# Add new projects here when you create them.
# Frozen projects (README says "not updated") do not belong in this list.
PROJECTS=(
    03-arm-bare-metal/day-11-can
    04-data-structures-algorithms/1-queue-fifo-task-communication
    04-data-structures-algorithms/6-integration-project
    05-freertos/2-sensor-reader-can-sender
    05-freertos/3-printf-mutex
)

# Warnings that GCC 13 lets through but that mean a broken API change:
#   incompatible-pointer-types      -> wrong callback signature
#   enum-conversion                 -> one enum type stored in another
#   implicit-function-declaration   -> calling a function that no longer exists
FATAL_WARNINGS='incompatible-pointer-types|enum-conversion|implicit-function-declaration'

LOG_DIR="build_logs"
mkdir -p "$LOG_DIR"

fail=0

for p in "${PROJECTS[@]}"; do
    log="$LOG_DIR/$(echo "$p" | tr '/' '_').log"

    if [ ! -d "$p" ]; then
        printf 'MISSING  %s\n' "$p"
        fail=1
        continue
    fi

    if ! make -C "$p" clean all > "$log" 2>&1; then
        printf 'FAIL     %s  (see %s)\n' "$p" "$log"
        grep -E "error|undefined reference" "$log" | head -5 | sed 's/^/         /'
        fail=1
        continue
    fi

    if grep -qE "$FATAL_WARNINGS" "$log"; then
        printf 'WARN     %s  (see %s)\n' "$p" "$log"
        grep -E "$FATAL_WARNINGS" "$log" | head -5 | sed 's/^/         /'
        fail=1
        continue
    fi

    other=$(grep -c "warning:" "$log")
    printf 'OK       %s  (%s other warnings)\n' "$p" "$other"
done

echo
if [ "$fail" -eq 0 ]; then
    echo "All projects OK - safe to bump the driver pin."
else
    echo "Something failed - do NOT commit the pin bump yet."
fi

exit "$fail"
