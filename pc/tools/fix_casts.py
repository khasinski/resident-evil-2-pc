#!/usr/bin/env python3
"""64-bit audit helper: rewrite the casts clang reports as truncating a pointer.

Reads a clang log (-Wpointer-to-int-cast, -Wvoid-pointer-to-int-cast) and replaces the cast type
at each reported position, (ULONG)/(UINT) -> (ULONGPTR), (LONG)/(INT) -> (LONGPTR). The value is
then pointer-sized; -Wshorten-64-to-32 shows where it is still stored in 32 bits.
"""
import re, sys, collections
log = open(sys.argv[1], errors='replace').read()
pat = re.compile(r"^(/[^:]+):(\d+):(\d+): warning: cast to smaller integer type '(\w+)'.*\[-W(?:void-)?pointer-to-int-cast\]", re.M)
sites = collections.defaultdict(set)
for f, l, c, t in pat.findall(log):
    sites[f].add((int(l), int(c), t))
repl = {'ULONG': 'ULONGPTR', 'UINT': 'ULONGPTR', 'LONG': 'LONGPTR', 'INT': 'LONGPTR'}
done = skipped = 0
for f, ss in sites.items():
    lines = open(f, encoding='latin-1').read().split('\n')
    for l, c, t in sorted(ss, key=lambda x: (x[0], -x[1])):
        s = lines[l - 1]
        m = re.match(r'\(\s*(%s)\s*\)' % t, s[c - 1:])
        if not m or t not in repl:
            skipped += 1
            print('skip %s:%d:%d %s' % (f, l, c, s[c - 1:c + 30]), file=sys.stderr)
            continue
        lines[l - 1] = s[:c - 1] + '(' + repl[t] + ')' + s[c - 1 + m.end():]
        done += 1
    open(f, 'w', encoding='latin-1').write('\n'.join(lines))
print('rewrote %d casts, skipped %d' % (done, skipped))
