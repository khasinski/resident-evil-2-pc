#!/bin/sh
# Development: run the AddressSanitizer build under lldb (sanitizer reports on task-thread stacks
# need lldb to unwind) and print the stop reason and the game frames.
# Usage: pc/tools/asan_lldb.sh <disc.cue> [seconds]
disc="$1"; secs="${2:-200}"
root="$(cd "$(dirname "$0")/../.." && pwd)"
ninja -C "$root/build/pc-asan" >/dev/null || exit 1
cmds="$(mktemp)"; printf 'bt 12\nkill\n' > "$cmds"
ASAN_OPTIONS=detect_leaks=0 timeout "$secs" lldb -b -o run -K "$cmds" -- "$root/build/pc-asan/resident-evil-2-pc" "$disc" 2>&1 |
    grep -E "^\s+(\*\s+)?frame #|stop reason|^\[room\]|^\[adr32\]|^\[mock\]|^\[em\]|exited with" | grep -v "libclang_rt\|libsystem" | head -24
rm -f "$cmds"
