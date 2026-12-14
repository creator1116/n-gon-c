# turn 479: Chrome 153, n-gon's pause menu LEFT column (build.generatePauseLeft) with every <details> open, after the C's NGON_AUTOPLAY_PAUSE picks:
# usage: python3 tools/pgl_chrome_probe.py "<NGON_PAUSE_TECHS list>" out.json <1 open | 0 closed> <difficulty or -1>; then the C with NGON_PAUSE_TECHS, NGON_PG_OPEN, NGON_PG_DIFF, NGON_AUTOPLAY=50 NGON_AUTOPLAY_PAUSE=1 NGON_PGL_DUMP=dump.txt; python3 tools/pgl_compare.py out.json dump.txt
# each module's box, the header's pieces, every summary, every .pause-details box and every text line's baseline (0 x 0 inline-block markers)
from playwright.sync_api import sync_playwright
import json, sys
PT=sys.argv[1] if len(sys.argv)>1 else 'nail-bot,ICBM,tungsten carbide,ricochet,fragmentation,fragmentation,-ricochet'; OUT=sys.argv[2] if len(sys.argv)>2 else 'pgl_chrome.json'; OPEN=(sys.argv[3] if len(sys.argv)>3 else '1')=='1'; DIFF=int(sys.argv[4]) if len(sys.argv)>4 else -1
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':int(__import__('os').environ.get('NGON_W','1600')),'height':900},device_scale_factor=1)
    errs=[]; pg.on('pageerror',lambda e: errs.append(str(e)))
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate(f"window.__diff={DIFF}; window.__open={'true' if OPEN else 'false'}")
    pg.evaluate("""(pt)=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      if (window.__diff >= 0) { simulation.difficultyMode = window.__diff; level.constraintDescription1 = 'constraint one'; level.constraintDescription2 = 'constraint two'; }
      simulation.paused = true; build.pauseGrid();}""", PT)
    pg.wait_for_timeout(300)
    out=pg.evaluate("""()=>{
      const L=document.getElementById('pause-grid-left'); for(const d of L.querySelectorAll('details')) d.open=window.__open;
      const mk=()=>{const i=document.createElement('i');i.className='mkb';i.style.cssText='display:inline-block;width:0;height:0;margin:0;padding:0';return i};
      const startMk=(el)=>{ // a marker at the start of el's first line and after each of its <br>s that has content after it
        el.insertBefore(mk(), el.firstChild);
        for(const br of [...el.querySelectorAll('br')]){const r=document.createRange();r.setStartAfter(br);r.setEndAfter(el.lastChild);if(r.toString().trim()||r.cloneContents().querySelector('*:not(br)'))br.after(mk());}
      };
      const R=(e)=>{const r=e.getBoundingClientRect();return [r.left,r.top,r.width,r.height]};
      const mods=[...L.children]; const res={mods:mods.map(R)};
      const h=mods[0]; res.header={paused:R(h.querySelector('.color-paused')), press:R(h.querySelector('em')), button:R(h.querySelector('button')), boxes:[...h.querySelectorAll('input')].map(R), labels:[...h.querySelectorAll('label')].map(R)};
      // baselines of the header's label lines
      for(const l of h.querySelectorAll('label')) l.appendChild(mk()); h.querySelector('.color-paused').appendChild(mk()); h.querySelector('em').appendChild(mk()); h.querySelector('button').appendChild(mk());
      res.header.base=[...h.querySelectorAll('.mkb')].map(m=>m.getBoundingClientRect().top);
      res.details=[];
      for(const d of L.querySelectorAll('details')){
        const s=d.querySelector('summary'); s.appendChild(mk());
        if(!d.open){res.details.push({id:d.id, details:R(d), summary:R(s), sbase:s.querySelector('.mkb').getBoundingClientRect().top, box:null, lines:[]}); continue;}
        const pd=d.querySelector('.pause-details'); const inner=pd.querySelector('.pause-grid-module')||pd;
        const rows=pd.querySelectorAll('.pause-difficulty-row');
        if(rows.length) for(const r of rows) startMk(r); else if(inner.textContent.trim()||inner.querySelector('*')) startMk(inner);
        res.details.push({id:d.id, details:R(d), summary:R(s), sbase:s.querySelector('.mkb').getBoundingClientRect().top, box:R(pd), inner:R(inner), rows:[...rows].map(R),
          lines:[...pd.querySelectorAll('.mkb')].map(m=>m.getBoundingClientRect().top), fs:getComputedStyle(inner).fontSize, lh:getComputedStyle(inner).lineHeight, nbr:inner.querySelectorAll('br').length});
      }
      res.cards=[];
      for(const ct of L.querySelectorAll('.card-text')){
        const t=ct.querySelector('.grid-title'); t.appendChild(mk()); t.after(mk());
        for(const br of [...ct.querySelectorAll('br')]) if(!t.contains(br)){const r=document.createRange();r.setStartAfter(br);r.setEndAfter(ct.lastChild);if(r.toString().trim()||r.cloneContents().querySelector('*:not(br)'))br.after(mk());}
        res.cards.push({ct:R(ct), title:t.querySelector('.mkb').getBoundingClientRect().top, lines:[...ct.querySelectorAll('.mkb')].filter(m=>!t.contains(m)).map(m=>m.getBoundingClientRect().top), t:t.textContent.trim()});
      }
      res.difficulty=simulation.difficultyMode; res.log=document.getElementById('text-log').innerHTML;
      return res;}""")
    out['errors']=errs; json.dump(out,open(OUT,'w'),indent=1)
    print('mods',[[round(v,4) for v in m] for m in out['mods']]); print('header',json.dumps(out['header']))
    for d in out['details']:
      if d['box']: print(d['id'],'details',d['details'],'summary',d['summary'],'sbase',d['sbase'],'box',d['box'],'inner',d['inner'],d['fs'],d['lh'],'lines',[round(v,4) for v in d['lines']])
    for c in out['cards']: print(c['t'][:30],c['ct'],c['title'],c['lines'])
    print('difficulty',out['difficulty'],'errors',errs[:2]); print('log',out['log'][:400])
    pg.screenshot(path='pgl_chrome.png'); b.close()
