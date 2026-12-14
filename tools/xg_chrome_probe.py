# Chrome 153: the experiment grid's card boxes and every text line's baseline (a 0 x 0 inline-block per line), 1600 x 900, device scale 1
# setup (turn 477): /tmp/t477/web = reference/ngon-baseline laid out as index.html, style.css, js/*.js, lib/matter.min.js; then
#   python3 tools/xg_chrome_probe.py 1600 && NGON_XG_DUMP=dump.txt NGON_AUTOPLAY=8 NGON_AUTOPLAY_EXPERIMENT=s ./ngon && python3 tools/xg_compare.py chrome_1600.json dump.txt
from playwright.sync_api import sync_playwright
import json, sys
W=int(sys.argv[1]) if len(sys.argv)>1 else 1600
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
    pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    errs=[]; pg.on('pageerror',lambda e: errs.append(str(e)))
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("openExperimentMenu()"); pg.wait_for_timeout(800)
    import os
    if os.environ.get('PICKS'):   # turn 487: the C's NGON_AUTOPLAY_EXPERIMENT picks (gun 0, field 2, the first 3 enabled plain techs), for NGON_XG_DUMP_AFTER=2 NGON_AUTOPLAY=14 NGON_AUTOPLAY_EXPERIMENT=s
        pg.evaluate("""()=>{build.choosePowerUp(0,'gun'); build.choosePowerUp(2,'field'); let k=0; for(let i=0;i<tech.tech.length&&k<3;i++){const e=document.getElementById('tech-'+i); if(e&&!e.classList.contains('experiment-grid-disabled')&&!tech.tech[i].isGunTech&&!tech.tech[i].isFieldTech&&!tech.tech[i].isJunk&&!tech.tech[i].isLore){build.choosePowerUp(i,'tech');k++}}}"""); pg.wait_for_timeout(400)
    out=pg.evaluate("""()=>{
      const mk=()=>{const i=document.createElement('i');i.className='mkb';i.style.cssText='display:inline-block;width:0;height:0;margin:0;padding:0';return i};
      const res=[];
      for(const ct of document.querySelectorAll('#experiment-grid .card-text')){
        const mod=ct.closest('.experiment-grid-module'); if(!mod) continue;
        const t=ct.querySelector('.grid-title'); if(t) t.appendChild(mk());
        if(t) t.after(mk()); for(const br of [...ct.querySelectorAll('br')]) if(!t||!t.contains(br)){const r=document.createRange();r.setStartAfter(br);r.setEndAfter(ct.lastChild);const f=r.cloneContents();if(r.toString().trim()||f.querySelector('*:not(br)'))br.after(mk());}
      }
      for(const ct of document.querySelectorAll('#experiment-grid .card-text')){
        const mod=ct.closest('.experiment-grid-module'); if(!mod) continue;
        const r=mod.getBoundingClientRect(), c=ct.getBoundingClientRect(), t=ct.querySelector('.grid-title');
        const ms=[...ct.querySelectorAll('.mkb')]; const tb=t?t.querySelector('.mkb').getBoundingClientRect().top:null;
        const lines=ms.filter(m=>!t||!t.contains(m)).map(m=>m.getBoundingClientRect().top);
        res.push({id:mod.id, mod:[r.left,r.top+scrollY,r.width,r.height], ct:[c.left,c.top+scrollY,c.width,c.height], title:tb+scrollY, lines:lines.map(v=>v+scrollY), title_text:t?t.textContent.trim():''});
      }
      const g=document.getElementById('experiment-grid').getBoundingClientRect();
      return {grid:[g.left,g.top+scrollY,g.width,g.height], cw:document.documentElement.clientWidth, cards:res};
    }""")
    out['errors']=errs
    json.dump(out,open(f'chrome_{W}.json','w'),indent=0)
    print(len(out['cards']),'cards; grid',out['grid'],'clientWidth',out['cw'],'errors',errs[:3])
    print(out['cards'][0]); print(out['cards'][1])
    b.close()
