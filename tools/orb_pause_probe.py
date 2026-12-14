# turn 486: the pause menu after picks (as tools/pause_clean_shot.py) -> OUT.png + OUT.json of its icons. Usage: python3 tools/orb_pause_probe.py "<techs>" OUT
import sys, json
from playwright.sync_api import sync_playwright
PT, OUT = sys.argv[1], sys.argv[2]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':1600,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate("""(pt)=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      simulation.paused = true; build.pauseGrid();}""", PT)
    pg.wait_for_timeout(300); pg.screenshot(path=OUT+'.png')
    out=pg.evaluate("""()=>{const res=[];const effOp=e=>{let o=1;for(let n=e;n&&n.nodeType==1;n=n.parentElement)o*=+getComputedStyle(n).opacity;return o};
      for(const e of document.querySelectorAll('#pause-grid-left *, #pause-grid-right *')){ if(!/circle/.test(e.className)) continue; if(e.closest('.tooltiptext')) continue;
        const cs=getComputedStyle(e); const bw=parseFloat(cs.borderTopWidth); if(cs.backgroundColor==='rgba(0, 0, 0, 0)'&&!(bw>0&&cs.borderTopStyle!=='none')) continue;
        const r=e.getBoundingClientRect(); if(r.bottom<0||r.top>900) continue; res.push({cls:e.className,r:[r.left,r.top,r.width,r.height],op:+cs.opacity,eop:effOp(e)});}
      return [{id:'pause',cls:'',icons:res}]}""")
    json.dump(out,open(OUT+'.json','w')); print(len(out[0]['icons'])); b.close()
