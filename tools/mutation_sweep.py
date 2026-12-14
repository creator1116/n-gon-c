"""Mutation sweep: disable each function in a file, check the suite notices.

Usage:  python3 tools/mutation_sweep.py <file.c> <lo> <hi>
        (results accumulate in /tmp/sweep_<file>.json)

Judges by EXIT CODE, not by grepping FAIL (turn 83):
  exit 0  -> suite passed, mutation unnoticed  -> VACUOUS
  exit 1  -> assertions failed                 -> covered
  other   -> crashed / timed out               -> covered (loudly)

Only the target file is recompiled per mutation; every other unit is built
once into /tmp/obj. This works for bullet.c because it compiles its own
implementation and the 12 files that #include it take only the interface
(`#define BULLET_INTERFACE_ONLY`) — so a BODY mutation changes bullet.o alone.

Only `void` functions are mutated: `if (1) return;` in a non-void body is a
compile error, and giving it a return value would be a guess.
"""
import re, subprocess, sys, json, os, glob
CF = "-std=c99 -O2 -w"
target = sys.argv[1]
lo, hi = int(sys.argv[2]), int(sys.argv[3])
stem = os.path.splitext(os.path.basename(target))[0]
out = '/tmp/sweep_%s.json' % stem

def prebuild():
    os.makedirs('/tmp/obj', exist_ok=True)
    for f in glob.glob('/tmp/obj/*.o'): os.remove(f)
    srcs = [s for s in glob.glob('src/*.c')
            if os.path.basename(s) not in ('main.c', 'render_sdl.c', stem + '.c')]
    for s in srcs:
        subprocess.run('gcc %s -c %s -o /tmp/obj/%s.o' %
                       (CF, s, os.path.splitext(os.path.basename(s))[0]),
                       shell=True, check=True)

MUT = '/tmp/mut_src.c'

def cycle():
    # compile the MUTATED COPY, never the real file. The first version of this
    # tool wrote the mutation into src/ and restored it afterwards; a timeout
    # between the two left bullet.c corrupted (turn 122). -Isrc keeps every
    # relative #include resolving exactly as it does in place.
    if subprocess.run('gcc %s -Isrc -c %s -o /tmp/obj/%s.o 2>/dev/null && '
                      'gcc -o /tmp/mut /tmp/obj/*.o -lm 2>/dev/null'
                      % (CF, MUT, stem), shell=True).returncode:
        return 'nobuild'
    rc = subprocess.run('timeout 60 /tmp/mut >/dev/null 2>&1', shell=True).returncode
    return 'vacuous' if rc == 0 else ('covered' if rc == 1 else 'crash')

if __name__ == '__main__':
    src = open(target).read()
    # only the implementation region, and only void functions
    # the implementation region: after `#ifndef <X>_INTERFACE_ONLY` for files
    # that are #included as an interface elsewhere (bullet.c, mob.c), or the
    # whole file for a standalone unit (player.c). Was hardcoded to bullet.
    mm = re.search(r'#ifndef [A-Z]+_INTERFACE_ONLY', src)
    start = mm.start() if mm else 0
    defs = [(m.group(1), m.end()) for m in
            re.finditer(r'^(?:static\s+)?void\s+([a-zA-Z_]\w*)\(([^;]*?)\)\s*\{',
                        src, re.M) if m.start() > start]
    # --sample N: a SEEDED random sample instead of a full sweep, for files
    # too large to sweep whole (tech.c's 1112 functions would take ~2 hours).
    # Fixed seed so the same sample reruns; results are an ESTIMATE and must
    # be reported with their uncertainty, not as a count.
    if '--sample' in sys.argv:
        import random
        n = int(sys.argv[sys.argv.index('--sample') + 1])
        rng = random.Random(20260924)
        defs = sorted(rng.sample(defs, min(n, len(defs))), key=lambda d: d[1])
        out = out.replace('.json', '_sample.json')
    if lo == 0 and not os.path.exists(out) and '--nobuild' not in sys.argv:
        prebuild()
    res = json.load(open(out)) if os.path.exists(out) \
          else {'vacuous': [], 'covered': [], 'crash': [], 'nobuild': []}
    for name, pos in defs[lo:hi]:
        open(MUT, 'w').write(src[:pos] + '\n    if (1) return;\n' + src[pos:])
        res[cycle()].append(name)
        json.dump(res, open(out, 'w'))     # checkpoint every mutation
    # the real source was never modified, so there is nothing to restore
    print('%s %d-%d of %d | vacuous %d  covered %d  crash %d  nobuild %d' %
          (stem, lo, hi, len(defs), len(res['vacuous']), len(res['covered']),
           len(res['crash']), len(res['nobuild'])))
