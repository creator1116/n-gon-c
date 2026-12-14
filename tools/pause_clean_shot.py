# turn 484: Chrome 153, n-gon's pause menu after the given picks, captured clean (no probe markers: turn 478's pg_chrome_probe inserts a 0 x 0 inline-block
# after each title, which turns the collapsed whitespace before the description into a visible space). Usage: python3 tools/pause_clean_shot.py "<NGON_PAUSE_TECHS list>" out.png
import sys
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
    pg.wait_for_timeout(300); pg.screenshot(path=OUT); b.close()
