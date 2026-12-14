# turn 486: Chrome 153 experiment grid (1600 px default, picks as NGON_AUTOPLAY_EXPERIMENT) -> orb_W.png + orb_W.json: every painted CSS icon (border box, its line baseline, opacity). Usage: python3 tools/orb_chrome_probe.py [W]
import sys, json
from playwright.sync_api import sync_playwright
W=int(sys.argv[1]) if len(sys.argv)>1 else 1600
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox','--allow-file-access-from-files'])
    pg=b.new_page(viewport={'width':W,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("openExperimentMenu()"); pg.wait_for_timeout(800)
    pg.evaluate("""()=>{ build.choosePowerUp(0,'gun'); build.choosePowerUp(2,'field');
      let k=0; for(let i=0;i<tech.tech.length&&k<3;i++){const e=document.getElementById('tech-'+i); if(e&&!e.classList.contains('experiment-grid-disabled')&&!tech.tech[i].isGunTech&&!tech.tech[i].isFieldTech&&!tech.tech[i].isLore){build.choosePowerUp(i,'tech');k++;}}}""")
    pg.mouse.move(5,5); pg.wait_for_timeout(900)
    pg.screenshot(path=f'orb_{W}.png')
    out=pg.evaluate("""()=>{
      const res=[];
      const effOp=e=>{let o=1;for(let n=e;n&&n.nodeType==1;n=n.parentElement)o*=+getComputedStyle(n).opacity;return o};
      for(const m of document.querySelectorAll('#experiment-grid .experiment-grid-module')){
        const ct=m.querySelector('.card-text'); if(!ct) continue;
        const icons=[];
        for(const e of ct.querySelectorAll('div,span')){
          const cs=getComputedStyle(e); const bw=parseFloat(cs.borderTopWidth);
          if(cs.backgroundColor==='rgba(0, 0, 0, 0)'&&!(bw>0&&cs.borderTopStyle!=='none')) continue;
          if(e.closest('.tooltiptext')) continue;
          if(!/circle/.test(e.className)) continue;
          const r=e.getBoundingClientRect();
          // first visible glyph after this element
          const mk=document.createElement('i');mk.style.cssText='display:inline-block;width:0;height:0;margin:0;padding:0;border:0';e.after(mk);const bl=mk.getBoundingClientRect().top+scrollY;mk.remove();
          icons.push({fs:parseFloat(cs.fontSize),bl,bs:cs.boxSizing,ml:cs.marginLeft,mb:cs.marginBottom,cls:e.className,r:[r.left,r.top+scrollY,r.width,r.height],bg:cs.backgroundColor,bw:bw,bc:cs.borderTopColor,br:cs.borderTopLeftRadius,op:+cs.opacity,eop:effOp(e),pos:cs.position});
        }
        // x of first glyph of the title name link
        const t=ct.querySelector('.grid-title'); let nameX=null;
        if(t){const a=t.querySelector('a')||null; if(a){const rg=document.createRange(); const tn=a.firstChild; if(tn&&tn.nodeType==3){rg.setStart(tn,0);rg.setEnd(tn,1);nameX=rg.getBoundingClientRect().left}}}
        res.push({id:m.id,cls:m.className,icons,nameX});
      }
      return res}""")
    json.dump(out,open(f'orb_{W}.json','w'))
    from collections import Counter
    c=Counter(i['cls'] for r in out for i in r['icons']); print(c)
    for r in out[:3]+[x for x in out if 'gunTech' in json.dumps(x) or 'instant' in json.dumps(x)][:3]: print(r['id'],r['nameX'],r['icons'][:3])
    b.close()
