#!/usr/bin/env python3
"""Flag C statements where two Math.random draws are unsequenced (turn 427).

C leaves the order of function arguments, of the operands of + - * / etc., and of
initializer-list elements unspecified, while JS evaluates left to right. Two draws in
one such place can come out in the other order: at a constant random the comparison
cannot see it, at a real seed every later draw shifts. Sequenced (not flagged): && || ?:
and a top-level comma (declarator list / comma operator).

usage: tools/rnd_order_scan.py [files...]   (default src/*.c); exit 1 if any flagged.
"""
import re, sys, glob

DRAW = re.compile(r'\b(level_rnd|srnd|spawn_rnd|trnd|mrnd|pu_rnd|p_rnd|rnd|eng_rnd|lrnd|sim_rnd|chk_rnd|math_random|up_r200)\s*\(\s*\)')


def strip(src):
    """blank out comments and string/char literals, keeping offsets"""
    out, i, n = list(src), 0, len(src)
    while i < n:
        c = src[i]
        if src.startswith('/*', i):
            j = src.find('*/', i + 2); j = n if j < 0 else j + 2
            for k in range(i, j):
                if out[k] != '\n': out[k] = ' '
            i = j
        elif src.startswith('//', i):
            j = src.find('\n', i); j = n if j < 0 else j
            for k in range(i, j): out[k] = ' '
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and src[j] != c:
                j += 2 if src[j] == '\\' else 1
            for k in range(i + 1, min(j, n)): out[k] = ' '
            i = j + 1
        else:
            i += 1
    return ''.join(out)


def sequenced(text):
    """text between two draws at their common bracket level (deeper brackets removed)"""
    return '&&' in text or '||' in text or '?' in text or ':' in text


def _closes_condition(stmt, ia, ib):
    """True if a control statement's condition paren closes between the two draws"""
    m = re.match(r'\s*((case [^:]+|default):\s*)?(\}\s*)?(else\s+)?(if|while|switch)\s*\(', stmt)
    if not m: return False
    d, i = 1, m.end()
    while i < len(stmt) and d:
        if stmt[i] == '(': d += 1
        elif stmt[i] == ')': d -= 1
        i += 1
    return ia < i <= ib


def scan(path):
    rawlines = open(path).read().split('\n')
    src = strip(open(path).read())
    hits = []
    # statements: split at ; and { } at any depth (a crude but adequate unit here)
    start = 0
    for m in re.finditer(r'[;{}]', src):
        stmt_end = m.start()
        stmt = src[start:stmt_end]
        base = start
        start = m.end()
        draws = list(DRAW.finditer(stmt))
        if len(draws) < 2: continue
        if re.match(r'\s*for\s*\(', stmt): continue
        for a, b in zip(draws, draws[1:]):
            # depth profile from a's end to b's start
            depth, mind, seg = 0, 0, []
            levels = []
            between = stmt[a.end():b.start()]
            for ch in between:
                if ch in '([': depth += 1
                elif ch in ')]': depth -= 1; mind = min(mind, depth)
            # keep only characters at the common level (mind)
            depth = 0; keep = []
            for ch in between:
                if ch in '([': depth += 1; continue
                if ch in ')]': depth -= 1; continue
                if depth == mind: keep.append(ch)
            keep = ''.join(keep)
            if sequenced(keep): continue
            if mind < 0 and re.match(r'\s*((case [^:]+|default):\s*)?(\}\s*)?(else\s+)?(if|while|switch)\s*\(', stmt[:a.start()][::-1][::-1]) and \
               _closes_condition(stmt, a.start(), b.start()): continue   # if (draw) body(draw): the condition first
            # the common level: how deep inside the statement's own brackets
            pre = stmt[:a.start()]
            d0 = 0
            for ch in pre:   # a for header's closing paren (a stray ')' here) resets the depth
                if ch in '([': d0 += 1
                elif ch in ')]': d0 = max(0, d0 - 1)
            d0 += mind
            if d0 <= 0 and ',' in keep and not re.search(r'=\s*\{', pre): continue   # declarator list / comma operator
            line = src.count('\n', 0, base + a.start()) + 1
            if 'rnd-order: ok' in rawlines[line - 1]: break
            hits.append((path, line, ' '.join(stmt.split())[:160]))
            break
    return hits


if __name__ == '__main__':
    files = sys.argv[1:] or sorted(glob.glob('src/*.c'))
    allh = [h for f in files for h in scan(f)]
    for p, l, s in allh: print(f'{p}:{l}: {s}')
    print(f'{len(allh)} unsequenced draw sites', file=sys.stderr)
    sys.exit(1 if allh else 0)
