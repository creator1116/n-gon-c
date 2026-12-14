#!/usr/bin/env python3
"""Print a JS unit's drawing code compactly: every run of ctx lines with the control lines around it (porting aid, turn 338).
usage: tools/js_draw_lines.py spawn.js sucker [more units...]"""
import sys, re, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__))); import measure_port as M
f = sys.argv[1]; path = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'reference', 'ngon-baseline', f)
L = open(path).read().replace('\r', '').split('\n'); S = M.strip_js('\n'.join(L)).split('\n')
us = {u['name']: u for u in M.js_units(path, f.replace('.js', ''))}
for name in sys.argv[2:]:
    u = us[name]; print('=== %s (%s:%d-%d) emits %d' % (name, f, u['a'] + 1, u['b'], u['emits']))
    keep = set()
    for i in range(u['a'], u['b']):
        if 'ctx.' in S[i] or re.search(r'healthBar\d\(\)', S[i]):
            keep.update(range(max(u['a'], i - 2), min(u['b'], i + 2)))
    last = -2
    for i in sorted(keep):
        if not S[i].strip(): continue
        if i != last + 1: print('   ...')
        print('%6d %s' % (i + 1, S[i].rstrip()[:150])); last = i
