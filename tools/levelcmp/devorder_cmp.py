#!/usr/bin/env python3
# turn 466: compare one level's device calls (devorder.sh). n-gon's portal queries run on the map halves (portal[2], portal[3]);
# hazard's opticalQuery / heatQuery and laser's motionQuery are the C's one query; helper methods the C folds into its do
# (hazard levelRise, transport changeDirection, ...) are left out.
import json, sys
L = sys.argv[1]
try: J = json.loads(json.loads(open(f'/tmp/t466/J_{L}.json').read()))
except Exception: print(L, 'NO DATA'); sys.exit()
KEEP = {'query': 'query', 'opticalQuery': 'query', 'heatQuery': 'query', 'motionQuery': 'query', 'push': 'push', 'move': 'move',
        'openClose': 'openClose', 'moveOnTouch': 'moveOnTouch', 'do': 'do', 'queryRemove': 'query', 'queryPlayer': 'query', 'trainStop': 'move'}   # button's three queries: the C's button_do modes; transport_do is trainStop()
j = []
for c, k, i, m in J:
    if m not in KEEP: continue
    if k == 'portal':
        if i % 4 < 2: continue
        i = i // 4 * 2 + i % 4 - 2
    j.append((c, k, i, KEEP[m]))
c = [(int(w[1]), w[2], int(w[3]), w[4]) for w in (l.split() for l in open(f'/tmp/t466/C_{L}.txt'))]
if j == c: print(L, 'same', len(j)); sys.exit()
for cyc in sorted(set(x[0] for x in j) | set(x[0] for x in c)):
    a = [x[1:] for x in j if x[0] == cyc]; b = [x[1:] for x in c if x[0] == cyc]
    if a != b:
        print(L, 'DIFF cycle', cyc, '\n   JS', a, '\n   C ', b); break
