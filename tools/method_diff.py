#!/usr/bin/env python3
"""method_diff.py [-b] NAME... — print a JS method body and the logic constants
missing from its C closure. Mirrors project_audit's closure exactly."""
import sys, os, re
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import project_audit as PA

def analyse(js_file, c_file, prefixes, name, show_body):
    jtext = open(os.path.join(PA.UP, js_file), encoding='utf-8', errors='ignore').read()
    methods = PA.js_methods(jtext)
    if name not in methods: return False
    body = methods[name]
    logic, draw, kind = PA.classify(body, name)
    print(f"===== {js_file}:{name}  ({kind}) =====")
    if show_body: print(body)
    craw = open(os.path.join(PA.SRC, c_file), encoding='utf-8', errors='ignore').read()
    cclean = PA.strip_c(craw)
    own = PA.c_functions(craw, cclean)
    funcs = dict(PA.PROJECT_FUNCS); funcs.update(own)
    arrays = dict(PA.PROJECT_ARRAYS); arrays.update(PA.const_arrays(craw))
    names = set(funcs); own_names = set(own)
    graph = {}
    for nm, (_, cb) in funcs.items():
        callees = {c for c in re.findall(r'([a-zA-Z_]\w*)\s*\(', cb) if c in names and c != nm}
        for a in re.findall(r'(?:doFn|onDamage|onDeath|onHit|modeDo|enter|fire|grenadeFn|chooseFireMethod|fn)\s*=\s*([a-zA-Z_]\w*)', cb):
            if a in names: callees.add(a)
        graph[nm] = callees
    cands = []
    for p in prefixes: cands += [f"{p}_{name}", f"{p}_{PA.snake(name)}"]
    cands += [name, PA.snake(name)]
    pref = [c for c in cands if c in own_names]
    cands = pref if pref else [c for c in cands if c in names]
    seed = set(cands)
    for nm in names:
        if nm.startswith(name + '_') or any(nm.startswith(f"{c}_") for c in cands): seed.add(nm)
    seen = set(seed); frontier = set(seed)
    for _ in range(2):
        nxt = set()
        for f in frontier: nxt |= graph.get(f, set())
        nxt -= seen
        if not nxt: break
        seen |= nxt; frontier = nxt
    ctext = ''.join(funcs[f][0] for f in seen if f in funcs)
    for aname, abody in arrays.items():
        if aname in ctext: ctext += abody
    cc = PA.c_consts(ctext)
    missing = sorted(x for x in logic if x not in cc)
    present = sorted(x for x in logic if x in cc)
    pct = round(100*len(present)/len(logic)) if logic else 100
    print(f"\naudit: {pct}% ({len(present)}/{len(logic)})")
    print(f"seed: {sorted(seed)}")
    print(f"MISSING ({len(missing)}): {missing}")
    print(f"PRESENT ({len(present)}): {present}\n")
    return True

if __name__ == '__main__':
    show_body = '-b' in sys.argv
    names = [a for a in sys.argv[1:] if not a.startswith('-')]
    PA.build_project_tables()
    # `mine`, `laser`, `boost` and others exist in BOTH spawn.js and level.js.
    # PAIRS order silently picks spawn.js first, so a level.js map gets measured
    # against a mob of the same name. `--file level.js` forces the right one.
    only = None
    for a in sys.argv[1:]:
        if a.startswith('--file='): only = a.split('=', 1)[1]
    for name in names:
        for js, c, pfx in PA.PAIRS:
            if only and js != only: continue
            if not c: continue
            if not os.path.exists(os.path.join(PA.UP, js)): continue
            if analyse(js, c, pfx, name, show_body): break
