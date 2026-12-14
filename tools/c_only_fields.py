"""List fields read on n-gon's global objects in C that never appear in the JS.
Such a field is either a C-side helper (fine if documented) or a mistranslation
like turn 140's simulation.isTimeDilated. Output: object.field, C hit count, files."""
import re, glob, collections
js = ''.join(open(f, errors='ignore').read() for f in glob.glob('/mnt/user-data/uploads/*.js'))
objs = {'simulation':'simulation','m':'m','tech':'tech','b':'b','level':'level','powerUps':'powerUps'}
jsname = {'powerUps':'powerUps'}
hits = collections.defaultdict(lambda: collections.Counter())
for f in glob.glob('src/*.c') + glob.glob('src/*.h'):
    if 'headless_test' in f: continue
    src = open(f, errors='ignore').read()
    src = re.sub(r'/\*.*?\*/', '', src, flags=re.S)          # drop comments
    src = re.sub(r'//[^\n]*', '', src)
    src = re.sub(r'"(\\.|[^"\\])*"', '""', src)               # drop strings
    for o in objs:
        for mt in re.finditer(r'(?<![\w.>])' + o + r'\.([A-Za-z_]\w*)', src):
            hits[(o, mt.group(1))][f.split('/')[-1]] += 1
for (o, fld), c in sorted(hits.items()):
    if not re.search(r'\b' + re.escape(fld) + r'\b', js):
        print(f"{o}.{fld:28s} {sum(c.values()):4d}  {dict(c)}")
