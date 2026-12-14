"""density_audit.py: Matter's Body.setDensity -> setMass scales mass AND inertia
by the same ratio (newDensity / currentDensity). Flags C sites that scale one
without the other, or that set inertia by an invented formula.
Usage: python3 tools/density_audit.py [--all]"""
import re, sys
files = ['src/spawn.c', 'src/level.c', 'src/bullet.c', 'src/mob.c', 'src/powerup.c']
bad = 0; total = 0
for f in files:
    L = open(f).read().split('\n')
    owner = None
    for i, l in enumerate(L):
        mo = re.match(r'^(?:static )?(?:void|Mob \*|int|bool) \*?([a-zA-Z0-9_]+)\(', l)
        if mo: owner = mo.group(1)
        code = re.sub(r'/\*.*?\*/|//.*', '', l)
        mm = re.search(r'(\w+(?:->|\.|\[[^\]]*\]\.)?)mass\s*\*=\s*([^;]+);', code)
        if mm:
            total += 1
            who, factor = mm.group(1), mm.group(2).strip()
            near = re.sub(r'/\*.*?\*/|//.*', '', ' '.join(L[i:i + 2]))
            ok = re.search(re.escape(who) + r'inertia\s*\*=\s*' + re.escape(factor) + r'\s*;', near) or \
                 re.search(re.escape(who) + r'inertia\s*=\s*4\.0\s*\*\s*matter_vertices_inertia', near)   # Body.scale: recomputed
            if not ok:
                bad += 1
                print(f'{f}:{i+1}  {owner}: {who}mass *= {factor}  -- NO matching inertia *=')
            elif '--all' in sys.argv:
                print(f'{f}:{i+1}  {owner}: ok')
        if re.search(r'inertia\s*=\s*[^;=]*mass\s*\*', code):
            bad += 1
            print(f'{f}:{i+1}  {owner}: INVENTED inertia formula: {code.strip()[:80]}')
print(f'mass *= sites {total}, problems {bad}')
