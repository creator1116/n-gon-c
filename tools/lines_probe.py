# turn 482: card text rows without inserting markers (Range client rects of the text nodes), plus the controls, Chrome 153
from playwright.sync_api import sync_playwright
import json, sys
PT=sys.argv[1]; OUT=sys.argv[2]; SETUP=sys.argv[3] if len(sys.argv)>3 else ''
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':1600,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate("""([pt,setup])=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      eval(setup); simulation.paused = true; build.pauseGrid();}""", [PT,SETUP])
    pg.wait_for_timeout(300)
    out=pg.evaluate("""()=>{const res=[];
      for(const mod of document.querySelectorAll('#pause-grid-right .pause-grid-module')){
        const ct=mod.querySelector('.card-text')||mod; const w=document.createTreeWalker(ct,NodeFilter.SHOW_TEXT); const rows=[];
        let n; while((n=w.nextNode())){ if(!n.textContent.trim()) continue; const r=document.createRange(); r.selectNodeContents(n);
          for(const q of r.getClientRects()) rows.push([Math.round(q.top*64)/64, Math.round(q.bottom*64)/64, Math.round(q.left*64)/64, n.textContent.trim().slice(0,14)]); }
        const r=mod.getBoundingClientRect();
        res.push({id:mod.id, mod:[r.left,r.top,r.width,r.height], rows, ctl:[...mod.querySelectorAll('button,input')].map(e=>{const q=e.getBoundingClientRect(); return [e.tagName,q.left,q.top,q.width,q.height,e.value]})});
      } return res;}""")
    json.dump(out,open(OUT,'w'),indent=1)
    for c in out:
        print(c['id'], [round(v,4) for v in c['mod']], 'ctl', c['ctl'])
        for r in c['rows']: print('    ', r)
    b.close()
