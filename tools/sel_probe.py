# turn 480: Chrome 153, the five <select> cards in the experiment grid: card box, line tops, the select's box and its options' text widths
from playwright.sync_api import sync_playwright
import json, sys
W=int(sys.argv[1]) if len(sys.argv)>1 else 1600
NAMES=['prototypes','Unified Field Theory','zeitgeist','shotgun shell','nanoparticles']
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
    pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    errs=[]; pg.on('pageerror',lambda e: errs.append(str(e)))
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("openExperimentMenu()"); pg.wait_for_timeout(800)
    out=pg.evaluate("""(names)=>{
      const mk=()=>{const i=document.createElement('i');i.className='mkb';i.style.cssText='display:inline-block;width:0;height:0;margin:0;padding:0';return i};
      const res=[];
      for(const ct of document.querySelectorAll('#experiment-grid .card-text')){
        const t=ct.querySelector('.grid-title'); const nm=t.textContent.trim().replace(/\\s+/g,' ');
        if(!names.some(n=>nm.endsWith(n))) continue;
        const mod=ct.closest('.experiment-grid-module');
        t.appendChild(mk()); t.after(mk());
        for(const br of [...ct.querySelectorAll('br')]) if(!t.contains(br)){const r=document.createRange();r.setStartAfter(br);r.setEndAfter(ct.lastChild);if(r.toString().trim()||r.cloneContents().querySelector('*:not(br)'))br.after(mk());}
        const s=ct.querySelector('select');
        const r=mod.getBoundingClientRect(), c=ct.getBoundingClientRect();
        const cs=s?getComputedStyle(s):null;
        const sr=s?s.getBoundingClientRect():null;
        res.push({name:nm, html:ct.innerHTML, mod:[r.left,r.top+scrollY,r.width,r.height], ct:[c.left,c.top+scrollY,c.width,c.height],
          title:t.querySelector('.mkb').getBoundingClientRect().top+scrollY, lines:[...ct.querySelectorAll('.mkb')].filter(m=>!t.contains(m)).map(m=>m.getBoundingClientRect().top+scrollY),
          sel:sr?[sr.left,sr.top+scrollY,sr.width,sr.height]:null, selcs:cs?{fs:cs.fontSize,ff:cs.fontFamily,pad:cs.padding,bw:cs.borderWidth,br:cs.borderRadius,bg:cs.backgroundColor,color:cs.color,lh:cs.lineHeight,appearance:cs.appearance,margin:cs.margin}:null,
          opts:s?[...s.options].map(o=>o.text):null, selidx:s?s.selectedIndex:null});
      }
      return res;
    }""", NAMES)
    out_ = {'cards':out,'errors':errs}
    json.dump(out_,open(f'sel_{W}.json','w'),indent=0)
    for c in out: print(c['name'], [round(v,4) for v in c['mod']], [round(v,4) for v in c['ct']], round(c['title'],4), [round(v,4) for v in c['lines']], c['sel'], c['selcs'])
    print(errs[:3])
    pg.screenshot(path='sel_full.png')
    b.close()
