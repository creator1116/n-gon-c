#!/usr/bin/env python3
"""Screenshot n-gon's own bosses, for comparison with the C port's NGON_AUTOPLAY_BOSS shots.

Usage: tools/js_boss_shots.py WEBDIR OUTDIR NAME [NAME...]
WEBDIR holds index.html, style.css, js/*.js and lib/matter.min.js (n-gon's layout).
For each NAME: start a run, clear the map, build the C autoplay "arena" (a 6000-wide floor, two walls and a ceiling), put
the player at (0, -100), spawn spawn[NAME](900, -500), set the zoom to 1400 in both, keep the player unharmed and still, aim the mouse where
the C autoplay aims it (0.7 w, 0.52 h), and save PNGs 120, 280 and 420 cycles after the spawn (the C shots
at frames 150, 310 and 450; the boss is spawned on frame 30).
"""
import os, subprocess, sys, time
from playwright.sync_api import sync_playwright

webdir, outdir, names = sys.argv[1], sys.argv[2], sys.argv[3:]
os.makedirs(outdir, exist_ok=True)
srv = subprocess.Popen([sys.executable, '-m', 'http.server', os.environ.get('PORT', '8765'), '-d', webdir],
                       stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(1)
SETUP = """(name) => {
    simulation.clearMap();
    level.custom = () => {}; level.customTopLayer = () => {};
    simulation.ephemera = []; simulation.setZoom(1400);
    spawn.mapRect(-2000, 0, 6000, 200); spawn.mapRect(-2000, -1600, 200, 1600); spawn.mapRect(3800, -1600, 200, 1600); spawn.mapRect(-2000, -1800, 6000, 200);
    level.setPosToSpawn(0, -100);
    level.exit.x = 3500; level.exit.y = -20;
    level.addToWorld(); simulation.draw.setPaths();
    if (name === "tetherBoss" || name === "tetherBoss4") spawn[name](900, -500, { x: 900, y: -500 });   /* a level passes its pin; by name alone n-gon throws */
    else spawn[name](900, -500);
    window.__c0 = simulation.cycle;
    window.__keep = setInterval(() => { m.immuneCycle = m.cycle + 600; m.health = m.maxHealth; }, 5);
}"""
try:
    with sync_playwright() as p:
        br = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--use-gl=swiftshader', '--enable-unsafe-swiftshader'])
        for name in names:
            pg = br.new_page(viewport={'width': 1600, 'height': 900})
            errs = []
            pg.on('pageerror', lambda e: errs.append(str(e)))
            pg.goto('http://localhost:%s/index.html' % os.environ.get('PORT', '8765'))
            pg.wait_for_function('typeof simulation !== "undefined" && typeof spawn !== "undefined"')
            pg.mouse.move(1600 * 0.7, 900 * 0.52)
            try:
                pg.evaluate('simulation.startGame()')
                pg.wait_for_function('!simulation.clearNow && simulation.cycle > 10', timeout=20000)   # level.start runs on the next cycle
                pg.evaluate(SETUP, name)
            except Exception as e:
                errs.append('setup: ' + str(e))
            for dc, tag in ((120, 150), (280, 310), (420, 450)):
                try:
                    pg.wait_for_function('simulation.cycle >= window.__c0 + %d' % dc, timeout=20000)
                except Exception as e:
                    errs.append('wait %d: %s' % (dc, str(e)[:80])); break
                pg.mouse.move(1600 * 0.7, 900 * 0.52)
                pg.screenshot(path=os.path.join(outdir, 'js_%s_%03d.png' % (name, tag)))
            if errs: print(name, 'ERRORS:', ' | '.join(e[:160] for e in errs[:3]))
            else: print(name, 'ok')
            pg.close()
        br.close()
finally:
    srv.terminate()
