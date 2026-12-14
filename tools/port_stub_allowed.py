#!/usr/bin/env python3
"""(turn 472) One-shot: replaced the generator's `return true` allowed() stubs in src/tech.c with tech.js's bodies, translated
mechanically (haveGunCheck, === / !==, b.inventory.length, research.count, field names to fieldMode numbers, this.removeAmmo,
this.cost). Already applied; re-running finds nothing to change. Kept for the audit trail."""
import re
js=open('reference/ngon-baseline/tech.js').read()
p='src/tech.c'; c=open(p).read()
FIELDS=["field emitter","standing wave","perfect diamagnetism","negative mass","molecular assembler","plasma torch","time dilation","metamaterial cloaking","pilot wave","wormhole","grappling hook"]
def tr(e, name, cid):
    e=re.sub(r'//[^\n]*','',e)
    e=re.sub(r'\s+',' ',e).strip().rstrip(',').strip()
    e=re.sub(r'^return ','',e).rstrip('}').strip().rstrip(';').strip()
    e=re.sub(r'tech\.haveGunCheck\("([^"]+)", false\)',r'tech_haveGunCheck("\1", false)',e)
    e=re.sub(r'tech\.haveGunCheck\("([^"]+)"\)',r'tech_haveGunCheck("\1", true)',e)
    e=e.replace('===','==').replace('!==','!=')
    e=e.replace('b.inventory.length','b.inventoryLen').replace('powerUps.research.count','powerUps.researchCount')
    e=e.replace('b.guns[9]','b.guns[GUN_HARPOON]').replace('b.hasBotUpgrade()','b_hasBotUpgrade()').replace('tech.hasExplosiveDamageCheck()','tech_hasExplosiveDamageCheck()')
    e=re.sub(r'm\.fieldUpgrades\[m\.fieldMode\]\.name != "([^"]+)"',lambda m:'m.fieldMode != %d /* %s */'%(FIELDS.index(m.group(1)),m.group(1)),e)
    if name=='smelting': e=e.replace('this.removeAmmo()','(tech.isRailGun ? 5 : 1) * (2 + 2 * TECHN(%s).count) /* removeAmmo() */'%cid)
    e=e.replace('this.removeAmmo','30 /* this.removeAmmo */')
    e=e.replace('this.cost - 1','%s - 1 /* this.cost */')
    assert 'this.' not in e.replace('/* this.','') or name=='exponential growth', (name,e)
    return e
names=[]
for m in re.finditer(r'\n {8}name: [`"](.+?)[`"],',js):
    name=m.group(1); seg=js[m.end():m.end()+8000]
    seg=seg[:seg.find('\n        name:')] if '\n        name:' in seg else seg
    a=re.search(r'\n {8}allowed: \(\) =>([^\n]*)\n',seg) or re.search(r'\n {8}allowed\(\) \{([^\n]*?)\},? *(?://[^\n]*)?\n',seg) or re.search(r'\n {8}allowed\(\) \{(.*?)\n {8}\},',seg,re.S)
    # make sure it's this tech's allowed (no other name: in between)
    if not a or 'name:' in seg[:a.start()]: continue
    nm=re.sub(r'[^A-Za-z0-9]','_',name)
    fm=re.search(r'static bool (t(\d+)_'+re.escape(nm)+r'\w*?_allowed)\(void\) \{(.*?)\n\}',c,re.S)
    if not fm: continue
    cb=re.sub(r'\s+',' ',fm.group(3)).strip()
    if not re.fullmatch(r'return true;.*',cb): continue
    body=a.group(1)
    jb=re.sub(r'\s+',' ',re.sub(r'//[^\n]*','',body)).strip().rstrip(',')
    if jb in ('true','return true'): continue
    e=tr(body,name,str(int(fm.group(2))))
    if 'this.cost' in body:
        cost=re.search(r'\n {8}cost: (\d+)',seg); e=e%cost.group(1) if cost else e
    new='static bool %s(void) {   /* (turn 472: n-gon\'s allowed(); the generator returned true) */\n    return %s;\n}'%(fm.group(1),e)
    c=c[:fm.start()]+new+c[fm.end():]
    names.append(name)
open(p,'w').write(c)
print(len(names)); print(names)
