from playwright.sync_api import sync_playwright
with sync_playwright() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    pg=b.new_page(viewport={'width':1600,'height':900},device_scale_factor=1)
    pg.goto('file:///tmp/t477/web/index.html'); pg.wait_for_timeout(1500)
    pg.evaluate("simulation.startGame()"); pg.wait_for_timeout(1200)
    def setup(v):
        pg.evaluate("""(v)=>{if(!tech.tech.find(t=>t.name==='rifling').count){b.giveGuns("nail gun",22); b.giveGuns("missiles",22); for (const n of 'reserve,preserve,inverse,proportional,rifling'.split(',')) tech.giveTech(n);}
          tech.rifling=v; simulation.paused = true; build.pauseGrid(); window.__ev=[]; const s=document.querySelector('#pause-grid-right input'); s.addEventListener('input',()=>__ev.push('input:'+s.value)); s.addEventListener('change',()=>__ev.push('change:'+s.value)); s.addEventListener('click',()=>__ev.push('click'));}""", v)
        pg.wait_for_timeout(150)
    st=lambda: pg.evaluate("()=>[document.querySelector('#pause-grid-right input').value, tech.rifling, __ev.slice(), build.isExperimentSelection]")
    setup(1.2); pg.mouse.move(1488,107); pg.mouse.down(); print('down on thumb', st()); pg.mouse.move(1484,107); print('move to 1484', st()); pg.mouse.up(); print('up', st())
    setup(1.2); pg.mouse.move(1400,107); pg.mouse.down(); print('down on track 1400', st()); pg.mouse.move(1420,107); print('move 1420', st()); pg.mouse.move(1700,300); print('move far right/out', st()); pg.mouse.up(); print('up', st())
    setup(1.2); pg.mouse.move(1488,107); pg.mouse.down(); pg.mouse.up(); print('click thumb no move', st())
    setup(1.2); pg.mouse.move(1400,99); pg.mouse.down(); pg.mouse.up(); print('click on row 99 (box top)', st())
    setup(1.2); pg.mouse.move(1368.5,107); pg.mouse.down(); pg.mouse.up(); print('click at border left', st())
    b.close()
