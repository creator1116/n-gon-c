#!/usr/bin/env python3
"""Screenshot n-gon's player skins, for comparison with the C port's NGON_AUTOPLAY_SKIN shots (turn 350).

Usage: tools/js_skin_shots.py WEBDIR OUTDIR N [N...]   (N: the C's SKIN_* number, 0 = default ... 22 = hexagon)
Builds the C autoplay "arena", puts on m.skin[name] (after m.resetSkin), walks right for 40 cycles from 69 cycles in,
boosts at 199, and saves PNGs 99, 169 and 219 cycles after the skin went on (the C shots at frames 130, 200 and 250).
"""
import os, subprocess, sys, time
from playwright.sync_api import sync_playwright
SKINS = [None, 'none', 'favicon', 'egg', 'mech', 'polar', 'scaleInvariance', 'scaleInvariance2', 'strokeGap', 'eigenstate', 'energy',
         'tungsten', 'anodize', 'dilate', 'dilate2', 'CPT', 'verlet', 'stubs', 'Sleipnir', 'diegesis', 'cat', 'pareidolia', 'hexagon']
webdir, outdir, ns = sys.argv[1], sys.argv[2], [int(x) for x in sys.argv[3:]]
os.makedirs(outdir, exist_ok=True)
port = os.environ.get('PORT', '8766')
srv = subprocess.Popen([sys.executable, '-m', 'http.server', port, '-d', webdir], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
time.sleep(1)
SETUP = """(name) => {
    simulation.clearMap();
    level.custom = () => {}; level.customTopLayer = () => {};
    simulation.ephemera = []; simulation.setZoom(1400);
    spawn.mapRect(-2000, 0, 6000, 200); spawn.mapRect(-2000, -1600, 200, 1600); spawn.mapRect(3800, -1600, 200, 1600); spawn.mapRect(-2000, -1800, 6000, 200);
    level.setPosToSpawn(0, -100);
    level.exit.x = 3500; level.exit.y = -20;
    level.addToWorld(); simulation.draw.setPaths();
    m.resetSkin(); if (name) m.skin[name]();
    window.__c0 = simulation.cycle;
    window.__keep = setInterval(() => {
        const t = simulation.cycle - window.__c0;
        m.immuneCycle = 0; m.health = m.maxHealth;
        input.right = t > 69 && t < 109; input.left = false; input.up = false; input.fire = false;
        if (t >= 199 && !window.__boosted) { window.__boosted = true; powerUps.boost.endCycle = simulation.cycle + 600; }
    }, 2);
}"""
try:
    with sync_playwright() as p:
        br = p.chromium.launch(executable_path='/usr/bin/google-chrome', args=['--use-gl=swiftshader', '--enable-unsafe-swiftshader'])
        for n in ns:
            pg = br.new_page(viewport={'width': 1600, 'height': 900})
            errs = []
            pg.on('pageerror', lambda e: errs.append(str(e)))
            pg.goto('http://localhost:%s/index.html' % port)
            pg.wait_for_function('typeof simulation !== "undefined" && typeof spawn !== "undefined"')
            pg.mouse.move(1600 * 0.7, 900 * 0.52)
            try:
                pg.evaluate('simulation.startGame()')
                pg.wait_for_function('!simulation.clearNow && simulation.cycle > 10', timeout=20000)
                pg.evaluate(SETUP, SKINS[n])
            except Exception as e:
                errs.append('setup: ' + str(e))
            for dc, tag in ((99, 130), (169, 200), (219, 250)):
                try: pg.wait_for_function('simulation.cycle >= window.__c0 + %d' % dc, timeout=20000)
                except Exception as e: errs.append('wait %d: %s' % (dc, str(e)[:80])); break
                pg.mouse.move(1600 * 0.7, 900 * 0.52)
                pg.screenshot(path=os.path.join(outdir, 'jsskin_%d_%03d.png' % (n, tag)))
            print(n, SKINS[n], ('ERRORS: ' + ' | '.join(e[:160] for e in errs[:3])) if errs else 'ok')
            pg.close()
        br.close()
finally:
    srv.terminate()
