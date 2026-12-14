# turn 482: Chrome 153, the pause menu's tech.inputHTML controls: <button> (reserve, preserve) and <input type=range class=tech-slider>
from playwright.sync_api import sync_playwright
import json, sys
PT=sys.argv[1] if len(sys.argv)>1 else 'reserve,preserve,inverse,proportional,rifling'
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':1600,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    pg.evaluate("""(pt)=>{b.giveGuns("nail gun",22); b.giveGuns("missiles",22);
      for (const n of pt.split(',')) { if (n[0]==='-') tech.removeTech(tech.tech.findIndex(t=>t.name===n.slice(1)), true); else if (n) tech.giveTech(n); }
      simulation.paused = true; build.pauseGrid();}""", PT)
    pg.wait_for_timeout(300)
    out=pg.evaluate("""()=>{
      const R=document.getElementById('pause-grid-right'); const res=[];
      const cs=(e,ks)=>{const c=getComputedStyle(e); const o={}; for(const k of ks) o[k]=c[k]; return o};
      for(const mod of R.querySelectorAll('.pause-grid-module')){
        const r=mod.getBoundingClientRect(); const t=mod.querySelector('.grid-title');
        const ctl=[...mod.querySelectorAll('button,input')].map(e=>{const q=e.getBoundingClientRect(); return {tag:e.tagName, r:[q.left,q.top,q.width,q.height],
           cs:cs(e,['fontSize','fontFamily','fontWeight','lineHeight','padding','margin','borderTopWidth','borderTopColor','borderTopStyle','borderRadius','backgroundColor','color','appearance','width','height','verticalAlign','display','boxSizing','accentColor']),
           inner:e.tagName==='BUTTON'?[...e.querySelectorAll('strong')].map(s=>{const z=s.getBoundingClientRect();return [z.left,z.top,z.width,z.height]}):null, value:e.value}});
        const spans=[...mod.querySelectorAll('span[id],span[class*=label],span[class*=prop]')].map(e=>{const q=e.getBoundingClientRect(); return [e.id||e.className, q.left,q.top,q.width,q.height, e.textContent.trim()]});
        res.push({id:mod.id, title:t?t.textContent.trim():'', mod:[r.left,r.top,r.width,r.height], html:mod.querySelector('.card-text')?mod.querySelector('.card-text').innerHTML.slice(0,400):'', ctl, spans});
      }
      return res;}""")
    json.dump(out,open('ctl.json','w'),indent=1)
    for c in out:
        print(c['id'], c['title'], [round(v,3) for v in c['mod']])
        for k in c['ctl']: print('   ',k['tag'],[round(v,3) for v in k['r']], k['cs'], k['inner'], k['value'])
        for s in c['spans']: print('    span', s)
    pg.screenshot(path='ctl_chrome.png')
    b.close()
