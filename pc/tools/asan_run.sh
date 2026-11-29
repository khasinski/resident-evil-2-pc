#!/bin/sh
# Development: run the AddressSanitizer build (build/pc-asan) on Leon's disc for N seconds and
# print the first sanitizer report. Usage: pc/tools/asan_run.sh <disc.cue> [seconds] [log]
disc="$1"; secs="${2:-150}"; log="${3:-/tmp/bio2-asan.log}"
root="$(cd "$(dirname "$0")/../.." && pwd)"
ninja -C "$root/build/pc-asan" >/dev/null || exit 1
ASAN_OPTIONS=detect_stack_use_after_return=0:detect_leaks=0 timeout "$secs" \
    "$root/build/pc-asan/resident-evil-2-pc" "$disc" > "$log" 2>&1
grep -v '\[I\]\[\|\[D\]\[\|linkd\|Connection\]\|WindowTab\|plugin\]' "$log" | grep -A14 "ERROR: AddressSanitizer\|^\[room\]\|^\[adr32\]\|^\[mock\]" | grep -v "^    #[2-9][0-9]\|Shadow\|^  0x" | head -60
