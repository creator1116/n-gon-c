#!/usr/bin/env python3
"""Find Math.random() draws the port makes and then throws away (turn 471: b.grapple drew
drawStringControlMagnitude / drawStringFlip and dropped them). Prints three kinds of site:
  VOID    a draw cast to (void), or a variable holding one cast to (void)
  UNUSED  `double x = rnd()` with x never read in the next 40 lines
  MISSING a JS field or this.field set from Math.random() whose name appears nowhere in the
          C code (comments stripped, case-insensitive)
Every VOID site needs a comment saying why JS drops the value too. Re-run after porting."""
import re, glob
for f in sorted(glob.glob('src/*.c')):
    if 'headless' in f: continue
    L = open(f).read().split('\n')
    for i, l in enumerate(L):
        code = re.sub(r'/\*.*?\*/', '', l)
        if re.search(r'\(void\)\s*\w*rnd\(\)|\(void\)\s*(c\d|r\d|rq\w+)\b', code): print(f, i + 1, 'VOID', l.strip()[:150])
        for m in re.finditer(r'(?:const\s+)?double\s+(\w+)\s*=\s*\w*rnd\(\)', code):
            v = m.group(1); rest = code[m.end():] + '\n' + '\n'.join(L[i + 1:i + 40])
            if not re.search(r'\b%s\b' % v, rest): print(f, i + 1, 'UNUSED', v, l.strip()[:140])
for js in ['bullet', 'mob', 'spawn', 'player', 'powerup', 'level', 'tech', 'simulation']:
    J = open(f'reference/ngon-baseline/{js}.js').read().split('\n')
    C = open(f'src/{js}.c').read()
    C = re.sub(r'/\*.*?\*/', '', C, flags=re.S); C = re.sub(r'//[^\n]*', '', C)
    seen = set()
    for i, l in enumerate(J):
        if l.strip().startswith('//'): continue
        for m in re.finditer(r'(?:^|[\s{,])(\w+)\s*:\s*[^,]*Math\.random\(\)|this\.(\w+)\s*=\s*[^;]*Math\.random\(\)', l):
            n = m.group(1) or m.group(2)
            if n in ('x', 'y') or (js, n) in seen: continue
            seen.add((js, n))
            if not re.search(r'\b%s\b' % n, C, re.I): print(f'{js}.js', i + 1, 'MISSING', n, '|', l.strip()[:100])
