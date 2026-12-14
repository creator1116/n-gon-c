"""check_quoted_desc.py (turn 477): tech.js's double-quoted descriptions (skipped by gen_tech_desc.py before turn 477) against
TD_TEMPLATE in src/tech_desc_gen.c, after the browser-side conversion check_tech_desc.js applies (whitespace collapsed, <br> a newline,
strong / em / span kept, entities decoded)."""
import re, html
TJ = open('reference/ngon-baseline/tech.js', encoding='utf-8').read().replace('\r', '').split('\n')
G = open('src/tech_desc_gen.c', encoding='utf-8').read()
i = G.index('TD_TEMPLATE[JS_TD_TECHS] = {'); body = G[i:G.index('\n};', i)].split('\n')[1:]
TPL = [None if l.strip() == 'NULL,' else re.sub(r'\\(.)', lambda e: {'n': '\n', 't': '\t'}.get(e.group(1), e.group(1)), l.strip()[1:-2]) for l in body]
ENT = {'nbsp': ' ', 'amp': '&', 'lt': '<', 'gt': '>', 'quot': '"', 'apos': "'", 'ndash': '–', 'mdash': '—', 'times': '×', 'deg': '°', 'plusmn': '±', 'minus': '−', 'rarr': '→', 'larr': '←', 'hellip': '…'}
def conv(s):
    s = re.sub(r'[ \t\r\n]+', ' ', s); s = re.sub(r'<br\s*/?>', '\n', s); s = re.sub(r'<(?!/?(?:strong|em|span)\b)[^>]*>', '', s)
    s = s.replace('&lt;', '\x03').replace('&gt;', '\x04').replace('&amp;', '\x05')
    s = re.sub(r'&(\w+);', lambda m: ENT.get(m.group(1), m.group(0)), s)
    return re.sub(r' *\n *', '\n', s.replace('\x03', '&lt;').replace('\x04', '&gt;').replace('\x05', '&amp;')).strip()
starts = [k for k, l in enumerate(TJ) if re.match(r'^        name: *[`"]', l)]
n = ok = 0; bad = []
for k, a in enumerate(starts):
    seg = '\n'.join(TJ[a:starts[k + 1] if k + 1 < len(starts) else len(TJ)])
    if re.search(r'\n        description: *`', seg) or re.search(r'\n        descriptionFunction\s*\(\)', seg): continue
    q = re.search(r'\n        description: *"((?:\\.|[^"\\])*)"', seg)
    if not q: continue
    n += 1; js = conv(re.sub(r'\\(.)', lambda e: e.group(1), q.group(1)))
    if TPL[k] == js: ok += 1
    else: bad.append((k, js[:90], (TPL[k] or 'NULL')[:90]))
print(n, 'double-quoted descriptions:', ok, 'exact,', len(bad), 'different')
for b in bad[:10]: print(b)
