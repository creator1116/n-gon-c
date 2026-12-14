#!/usr/bin/env python3
"""field_audit.py — name-matched audit of player.js's m.fieldUpgrades pool.

The pool is data, not methods, so project_audit.py cannot see it (the same
blind spot that hid tech.js's 547-entry effect pool).

THREE EARLIER VERSIONS OF THIS TOOL GAVE 17%, 13% AND 0%-FOR-SOME-FIELDS, all
wrong, because they under-scoped the C side. A field's implementation in this
port is spread over THREE places:

  (a) its banner section   /* -- field N: <name> -- ... -- */  up to the next banner
  (b) functions whose name encodes the field   (field_molecularAssembler, ...)
  (c) every brace-block whose condition tests  m.fieldMode == N
      — n-gon implements a lot of field behaviour this way, in player.c and
        tech.c, far from the field's own code.

Anything that reports a field at 0% is far more likely to be a scoping bug in
this file than a genuinely absent field. Hand-check before believing a number:
`--show <field name>` prints the missing constants so they can be grepped.
"""
import re, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import tech_pool_audit as T

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
JS   = "/mnt/user-data/uploads/player.js"
CFILES = ["player.c", "tech.c"]          # where fieldMode logic actually lives

# field index -> name, in m.fieldUpgrades order (index 0 is the default)
def js_fields(text):
    """slice the pool by `name:` markers, bounded by the END OF THE ARRAY.
    A fixed window for the last entry overruns into whatever follows
    m.fieldUpgrades (m.shipMode's 20-point hull, for one) and inflated
    `grappling hook` with 40 foreign constants. Found by hand-check, not by
    the tool — always spot-check the worst-scoring field's missing list. """
    # anchor on the DECLARATION, not the first reference: `m.fieldUpgrades.length`
    # appears ~3000 lines earlier and slicing from there silently picked up
    # non-field objects.
    m0 = re.search(r'fieldUpgrades\s*:\s*\[', text)
    if not m0:
        raise SystemExit("fieldUpgrades declaration not found")
    i = m0.start()
    b = text.index('[', i)
    depth, j = 0, b
    while j < len(text):                       # balanced ] for the array
        if text[j] == '[': depth += 1
        elif text[j] == ']':
            depth -= 1
            if depth == 0: break
        j += 1
    seg = text[i:j]
    marks = [(m.start(), m.group(1)) for m in re.finditer(r'name:\s*"([^"]+)"', seg)]
    out = []
    for k, (pos, name) in enumerate(marks):
        end = marks[k + 1][0] if k + 1 < len(marks) else len(seg)
        out.append((k, name, seg[pos:end]))
    return out

def brace_block_from(text, i):
    """text[i] is somewhere before a '{'; return the balanced block after it"""
    b = text.find('{', i)
    if b < 0:
        return ""
    return T.brace_body(text, b)

def c_region(csrc, idx, name):
    """union of (a) banner section, (b) named funcs, (c) fieldMode == idx blocks,
    then (d) the CALL-GRAPH CLOSURE of every function named in (a)/(b).

    (d) is essential: field 2's whole C body is 14 lines delegating to
    m_pushMobsFacing / m_grabPowerUp / m_regenEnergy, so without closure it
    scored 17% while being largely present."""
    region = []
    key_variants = [name.replace(' ', '_'),
                    ''.join(w.capitalize() if i else w
                            for i, w in enumerate(name.split()))]
    for fname, c in csrc.items():
        # (a) banner sections
        marks = [(m.start(), m.group(1)) for m in
                 re.finditer(r'/\*+\s*-*\s*field\s+\d+:\s*([a-z ]+?)\s*-', c)]
        for k, (pos, secname) in enumerate(marks):
            if secname.strip() == name:
                end = marks[k + 1][0] if k + 1 < len(marks) else len(c)
                region.append(c[pos:end])
        # (b) functions whose name encodes the field
        for fn, body in T.c_all_funcs(c).items():
            if any(kv and kv in fn for kv in key_variants):
                region.append(body)
        # (c) blocks conditioned on fieldMode == idx
        for m in re.finditer(r'fieldMode\s*==\s*%d\b' % idx, c):
            region.append(brace_block_from(c, m.end()))
            region.append(c[m.start():m.start() + 400])   # ternaries / one-liners
    # (d) closure: pull in every function the region calls, 2 hops
    allf = {}
    for c in csrc.values():
        allf.update(T.c_all_funcs(c))
    seed = set()
    for chunk in region:
        for callee in re.findall(r'([a-zA-Z_]\w*)\s*\(', chunk):
            if callee in allf:
                seed.add(callee)
    for fn in T.closure(seed, allf, hops=2):
        region.append(allf[fn])
    return '\n'.join(region)

def main(show=None):
    js = open(JS, encoding="utf-8", errors="ignore").read()
    csrc = {f: open(os.path.join(ROOT, "src", f), encoding="utf-8",
                    errors="ignore").read() for f in CFILES}
    hit = tot = 0
    rows = []
    for idx, name, body in js_fields(js):
        want = T.logic_consts(body)
        if not want:
            continue
        got = set(T.NUM.findall(re.sub(r'//.*', '', c_region(csrc, idx, name))))
        got = {repr(int(float(x))) if float(x) == int(float(x)) else repr(float(x))
               for x in got}
        miss = sorted(want - got)
        hit += len(want & got); tot += len(want)
        rows.append((round(100 * len(want & got) / len(want)), name, miss, len(want)))
        if show and show == name:
            print(f"--- {name}: {len(miss)} of {len(want)} missing ---")
            print("   ", miss)
    rows.sort()
    print(f"field upgrades scored: {len(rows)}")
    for pct, name, miss, n in rows:
        print(f"  {pct:3}%  {name:26} {len(miss):3} of {n} missing")
    print(f"\nfield-system fidelity: {100*hit/tot:.0f}% ({hit}/{tot})")
    return hit, tot

if __name__ == "__main__":
    a = [x for x in sys.argv[1:] if not x.startswith('-')]
    main(' '.join(a) if a else None)
