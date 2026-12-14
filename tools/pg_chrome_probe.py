# turn 478: Chrome 153, n-gon's pause menu right column (build.generatePauseRight) after the C's NGON_AUTOPLAY_PAUSE picks: the sort box, every
# setup: /tmp/t477/web as in tools/xg_chrome_probe.py; python3 tools/pg_chrome_probe.py "<NGON_PAUSE_TECHS list>" out.json; NGON_PAUSE_TECHS=... NGON_AUTOPLAY=50 NGON_AUTOPLAY_PAUSE=1 NGON_PG_DUMP=dump.txt ./ngon; python3 tools/pg_compare.py out.json dump.txt
# card's boxes and every text line's baseline (a 0 x 0 inline-block per line), 1600 x 900, device scale 1
from playwright.sync_api import sync_playwright
import json, sys
import os; W=int(os.environ.get('NGON_W','1600')); PT=sys.argv[1] if len(sys.argv)>1 else 'nail-bot,ICBM,tungsten carbide,ricochet,fragmentation,fragmentation,-ricochet'; OUT=sys.argv[2] if len(sys.argv)>2 else 'pg_chrome.json'
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    errs=[]; pg.on('pageerror',lambda e: errs.append(str(e)))
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate("""(pt)=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      simulation.paused = true; build.pauseGrid();}""", PT)
    pg.wait_for_timeout(300)
    out=pg.evaluate("""()=>{
      const mk=()=>{const i=document.createElement('i');i.className='mkb';i.style.cssText='display:inline-block;width:0;height:0;margin:0;padding:0';return i};
      const R=document.getElementById('pause-grid-right'); const res=[];
      for(const mod of R.querySelectorAll('.pause-grid-module')){
        const ct=mod.querySelector('.card-text')||mod; const t=ct.querySelector('.grid-title');
        if(t){t.appendChild(mk()); t.after(mk());}
        for(const br of [...ct.querySelectorAll('br')]) if(!t||!t.contains(br)){const r=document.createRange();r.setStartAfter(br);r.setEndAfter(ct.lastChild);if(r.toString().trim()||r.cloneContents().querySelector('*:not(br)'))br.after(mk());}
      }
      for(const mod of R.querySelectorAll('.pause-grid-module')){
        const ct=mod.querySelector('.card-text'), t=(ct||mod).querySelector('.grid-title'), r=mod.getBoundingClientRect(), c=(ct||mod).getBoundingClientRect();
        res.push({id:mod.id||'lost', lost:!ct, mod:[r.left,r.top,r.width,r.height], ct:[c.left,c.top,c.width,c.height], title:t.querySelector('.mkb').getBoundingClientRect().top,
          lines:[...(ct||mod).querySelectorAll('.mkb')].filter(m=>!t.contains(m)).map(m=>m.getBoundingClientRect().top), title_text:t.textContent.trim(), fs:getComputedStyle(ct||mod).fontSize, lh:getComputedStyle(ct||mod).lineHeight});
      }
      const s=R.querySelector('.sort').getBoundingClientRect(), g=R.getBoundingClientRect();
      return {grid:[g.left,g.top,g.width,g.height], sort:[s.left,s.top,s.width,s.height], cards:res};
    }""")
    out['errors']=errs; json.dump(out,open(OUT,'w'),indent=0)
    print('grid',out['grid'],'sort',out['sort'],'errors',errs[:3])
    for c in out['cards']: print(c['id'],c['title_text'][:24],c['lost'],[round(v,4) for v in c['ct']],round(c['title'],4),[round(v,4) for v in c['lines']],c['fs'],c['lh'])
    pg.screenshot(path='pg_chrome.png'); b.close()
