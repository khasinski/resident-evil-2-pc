#!/usr/bin/env python3
"""64-bit audit helper: widen ULONG/LONG parameters that receive addresses.

For each -Wshorten-64-to-32 warning from a pointer-sized value ('ULONGPTR'/'LONGPTR'/'uintptr_t')
located in a call argument, find the callee and the argument index on the source line, then change
that parameter's type (ULONG/UINT -> ULONGPTR, LONG/INT -> LONGPTR) in every prototype and
definition of the callee under Bio2/prog. Function-pointer typedef calls are listed, not changed.
"""
import re, sys, glob, collections
log = open(sys.argv[1], errors='replace').read()
root = sys.argv[2]
pat = re.compile(r"^(/[^:]+):(\d+):(\d+): warning: implicit conversion loses integer precision: '(ULONGPTR|LONGPTR|uintptr_t|unsigned long)'(?: \(aka '[^']*'\))? to '(\w+)'", re.M)

def callee_at(line, col):
    """(name, arg index) of the innermost call whose argument list contains col (0-based)."""
    depth = 0; idx = 0; i = col - 2   # the character before the argument
    while i >= 0:
        ch = line[i]
        if ch in ')]': depth += 1
        elif ch in '([':
            if depth == 0:
                if ch == '[': return None
                j = i - 1
                while j >= 0 and line[j] == ' ': j -= 1
                m = re.search(r'([A-Za-z_]\w*)$', line[:j + 1])
                return (m.group(1), idx) if m else None
            depth -= 1
        elif ch == ',' and depth == 0: idx += 1
        i -= 1
    return None

calls = collections.defaultdict(set)
for f, l, c, src, dst in pat.findall(log):
    line = open(f, encoding='latin-1').read().split('\n')[int(l) - 1]
    r = callee_at(line, int(c))
    if r and r[0] not in ('if', 'while', 'for', 'switch', 'return', 'sizeof'):
        calls[r[0]].add(r[1])

files = glob.glob(root + '/**/*.[CH]', recursive=True)
texts = {f: open(f, encoding='latin-1').read() for f in files}
repl = {'ULONG': 'ULONGPTR', 'UINT': 'ULONGPTR', 'LONG': 'LONGPTR', 'INT': 'LONGPTR'}
changed = collections.Counter(); missing = []
for name, idxs in sorted(calls.items()):
    hit = False
    # declarations/definitions: a type before the name at line start (no '=' / ';' before it)
    decl = re.compile(r'^([ \t]*(?:extern\s+|static\s+)?[\w\s\*]+?\b)' + re.escape(name) + r'\s*\(([^;{)]*(?:\([^)]*\)[^;{)]*)*)\)', re.M)
    for f in files:
        t = texts[f]
        def fix(m):
            global hit
            params = m.group(2).split(',')
            for i in idxs:
                if i < len(params):
                    p = params[i]
                    q = re.sub(r'^(\s*(?:const\s+)?)(ULONG|UINT|LONG|INT)\b(?!\s*\*)', lambda mm: mm.group(1) + repl[mm.group(2)], p)
                    if q != p:
                        params[i] = q; changed[f] += 1
            return m.group(1) + name + '(' + ','.join(params) + ')'
        n = decl.sub(fix, t)
        if n != t:
            texts[f] = n; hit = True
    if not hit: missing.append(name)
for f, n in changed.items():
    open(f, 'w', encoding='latin-1').write(texts[f])
print('widened %d parameters in %d files' % (sum(changed.values()), len(changed)))
print('callees: ' + ' '.join('%s%s' % (k, sorted(v)) for k, v in sorted(calls.items())))
print('not found (function pointers/macros?): ' + ' '.join(missing))
