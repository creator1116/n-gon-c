// shot4.mjs url png timeoutMs expression: open the page in headless Chrome, wait for window.S.done (or the timeout),
// print JSON.stringify(eval(expression)), screenshot. (Rebuilt turn 451; the turn 413 original was lost with /tmp.)
import { createRequire } from 'module';
const require = createRequire('/opt/npm-tools/node_modules/');
const { chromium } = require('playwright');
const [url, png, tms, expr] = process.argv.slice(2);
const browser = await chromium.launch({ executablePath: '/usr/bin/google-chrome', args: ['--no-sandbox', '--disable-gpu', '--mute-audio', '--disable-background-timer-throttling', '--disable-renderer-backgrounding', '--disable-backgrounding-occluded-windows'] });
const page = await browser.newPage({ viewport: { width: 1600, height: 900 } });
page.on('pageerror', e => process.stderr.write('pageerror: ' + e.message + '\n'));
await page.goto(url);
const t0 = Date.now(), limit = +tms || 20000;
while (Date.now() - t0 < limit) {
  const done = await page.evaluate(() => !!(window.S && window.S.done)).catch(() => false);
  if (done) break;
  await new Promise(r => setTimeout(r, 200));
}
const out = await page.evaluate(e => { try { return eval(e); } catch (x) { return null; } }, expr);
console.log(JSON.stringify(out));
if (png) await page.screenshot({ path: png }).catch(() => {});
await browser.close();
