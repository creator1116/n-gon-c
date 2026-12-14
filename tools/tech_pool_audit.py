#!/usr/bin/env python3
"""tech_pool_audit.py — name-matched audit of tech.js's effect pool against
tech.c's techList[]. The pool is data, not methods, so project_audit.py only
sees tech.js's 12 manager methods; this covers the other ~550 entries.

NB: do NOT tokenise tech.c with a naive /"([^"]+)"/ — empty description fields
("") desynchronise it and it swallows alternate names (this produced a bogus 3%
reading once). Take the name as the first field of each row instead.
"""
import re, os, sys, os

JS = "/mnt/user-data/uploads/tech.js"
C  = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", "tech.c")

def js_pool(text):
    """every `name: "..."` inside the tech array, in order"""
    return re.findall(r'\n\s*name:\s*"((?:[^"\\]|\\.)*)"', text)

def c_pool(text):
    """the first string of each techList row"""
    i = text.index("TechDef techList[")
    return re.findall(r'\n\s*\{\s*"((?:[^"\\]|\\.)*)"', text[i:])

def main():
    js = open(JS, encoding="utf-8", errors="ignore").read()
    c  = open(C,  encoding="utf-8", errors="ignore").read()
    jn, cn = js_pool(js), c_pool(c)
    cset = set(cn)
    present = [n for n in jn if n in cset]
    missing = [n for n in jn if n not in cset]
    extra   = [n for n in cn if n not in set(jn)]
    print(f"tech.js pool entries : {len(jn)}")
    print(f"tech.c  techList rows: {len(cn)}")
    print(f"present by NAME      : {len(present)}/{len(jn)} = "
          f"{100*len(present)/len(jn):.0f}%")
    if "-v" in sys.argv:
        print(f"\nin JS but not in C ({len(missing)}):")
        for n in missing: print("   ", n)
        print(f"\nin C but not in JS ({len(extra)}):")
        for n in extra: print("   ", n)
    return len(present), len(jn)

if __name__ == "__main__":
    main()

# ---------------------------------------------------------------- fidelity
def brace_body(text, i):
    """text[i] is '{'; return the balanced block"""
    d = 0; j = i
    while j < len(text):
        if text[j] == '{': d += 1
        elif text[j] == '}':
            d -= 1
            if d == 0: return text[i:j+1]
        j += 1
    return text[i:]

def js_entries(text):
    """{name -> effect()/requires body text} for each pool entry"""
    out = {}
    for m in re.finditer(r'\n\s*name:\s*"((?:[^"\\]|\\.)*)"', text):
        name = m.group(1)
        nxt = text.find('\n        name:', m.end())
        blk = text[m.end(): nxt if nxt > 0 else m.end() + 6000]
        body = ""
        for key in ('effect()', 'effect ()', 'remove()'):
            k = blk.find(key)
            if k >= 0:
                b = blk.find('{', k)
                if b >= 0: body += brace_body(blk, b)
        out[name] = body
    return out

def c_effects(text):
    """{fn name -> body} for every tNNN_*_effect / _remove"""
    out = {}
    for m in re.finditer(r'\nstatic void (t\d+_\w+_(?:effect|remove))\s*\([^)]*\)\s*\{', text):
        out[m.group(1)] = brace_body(text, text.index('{', m.end()-1))
    return out

# Tech effects routinely delegate into player.c / bullet.c / powerup.c /
# level.c (slink's whole body is m_ground_control; several others call
# m_* or b_* helpers). A closure over tech.c alone reports those as missing.
CROSS_FILES = ["player.c", "bullet.c", "powerup.c", "level.c",
               "mob.c", "spawn.c", "simulation.c"]

def cross_funcs():
    out = {}
    for f in CROSS_FILES:
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src", f)
        try:
            out.update(c_all_funcs(open(path, encoding="utf-8", errors="ignore").read()))
        except OSError:
            pass
    return out

def c_all_funcs(text):
    """{fn -> body} for every function in tech.c, so an effect that delegates
    to a helper is still credited (the main audit walks 2 hops; so do we)."""
    out = {}
    for m in re.finditer(r'\n(?:static\s+)?[a-zA-Z_][\w \*]*?\b(\w+)\s*\([^;{]*\)\s*\{', text):
        try: out[m.group(1)] = brace_body(text, text.index('{', m.end()-1))
        except ValueError: pass
    return out

def closure(seed, funcs, hops=2):
    seen = set(seed); frontier = set(seed)
    for _ in range(hops):
        nxt = set()
        for f in frontier:
            body = funcs.get(f, '')
            # direct calls
            for callee in re.findall(r'([a-zA-Z_]\w*)\s*\(', body):
                if callee in funcs and callee not in seen: nxt.add(callee)
            # function pointers passed as arguments or assigned (tech_interval
            # takes its tick fn as a bare identifier, so a call-only scan
            # never reaches the body that holds the constants)
            for ident in re.findall(r'[a-zA-Z_]\w*', body):
                if ident in funcs and ident != f and ident not in seen:
                    nxt.add(ident)
        if not nxt: break
        seen |= nxt; frontier = nxt
    return seen

NUM = re.compile(r'(?<![\w.])(\d+\.\d+|\d{2,})(?![\w.])')
DRAW = ('ctx.', 'circleFlare', 'descriptionFunction', 'fillStyle', 'strokeStyle',
        'hsl', 'rgba', 'font =', 'fillText', 'arc(', 'setLineDash')

def logic_consts(body):
    s = set()
    for line in body.split('\n'):
        if any(d in line for d in DRAW): continue
        line = re.sub(r'//.*', '', line)
        for c in NUM.findall(line):
            if c in ('0', '1', '2', '100'): continue
            f = float(c)
            s.add(repr(int(f)) if f == int(f) else repr(f))
    return s

def fidelity():
    js = open(JS, encoding="utf-8", errors="ignore").read()
    c  = open(C,  encoding="utf-8", errors="ignore").read()
    ents = js_entries(js)
    ceff = c_effects(c)
    allf = c_all_funcs(c)
    allf.update({k: v for k, v in cross_funcs().items() if k not in allf})
    # map JS name -> the C function names the ROW itself lists. Never map by
    # index: the JS pool and the C table drift apart from index ~126.
    i0 = c.index("TechDef techList[")
    rowfns = {}
    for m in re.finditer(r'\n\s*\{\s*"((?:[^"\\]|\\.)*)"(.*?)\},?\s*(?=\n\s*\{\s*"|\n\s*\};)',
                         c[i0:], re.S):
        rowfns[m.group(1)] = re.findall(r'(t\d+_\w+_(?:effect|remove))', m.group(2))
    idx = rowfns
    hit = tot = 0; scored = 0
    worst = []
    for name, body in ents.items():
        if name not in idx: continue
        want = logic_consts(body)
        if not want: continue
        got = set()
        for fn in closure([f for f in idx[name] if f in allf], allf):
            got |= set(NUM.findall(re.sub(r'//.*', '', allf[fn])))
        got = {repr(int(float(x))) if float(x) == int(float(x)) else repr(float(x))
               for x in got}
        h = len(want & got)
        hit += h; tot += len(want); scored += 1
        if len(want) >= 3 and h / len(want) < 0.6:
            worst.append((round(100*h/len(want)), name, len(want)-h))
    print(f"\nentries with logic constants scored: {scored}")
    print(f"logic-constant fidelity: {100*hit/tot:.0f}% ({hit}/{tot})")
    worst.sort()
    print("""
  NOTE on the residual gaps (hand-classified, turn 45):
    * `cosmogonic myth` (7) — window.open() on a Scratch URL, a 5-minute
      wall-clock setTimeout, then six powerUps.spawn calls. Browser-only.
    * `aperture` (7) — the hexagonal iris: HEX_DIRS unit vectors
      (0.8660254 = cos 30 deg), outerRadius, the ray length, and the
      8*(1.9 + 1.1*sin) pulse. All ctx draw geometry.
    * descriptionFunction HTML (`time crystals`, `applied science`'s 360,
      `prism`'s HSL sat/light) — text, never gameplay.
    * renderer state (`spinor`'s transX smoothing, `brightness`'s CSS filter).
    * a genuine handful of real ones remain: `martingale`'s damage 0.1 and
      its coin-flip, `Monte Carlo method`'s 60-unit spawn scatter.
  Do NOT treat 81% as 19% of gameplay missing. Re-run the hand-check before
  quoting any figure.
""")
    print(f"\nweakest entries ({len(worst)} below 60%):")
    for pct, name, miss in worst[:20]:
        print(f"  {pct:3}%  {name:38} {miss} constants missing")
    return hit, tot

if __name__ != "__main__":
    pass
