import { spawn } from 'node:child_process'; import fs from 'node:fs';
const [url, out, waitMs] = [process.argv[2], process.argv[3], +(process.argv[4] || 7000)];
const port = 9300 + Math.floor(Math.random() * 500);
const ch = spawn('google-chrome', ['--headless=new', '--no-sandbox', '--disable-gpu', '--window-size=1600,900', `--remote-debugging-port=${port}`, `--user-data-dir=/tmp/brwtool/prof${port}`, 'about:blank'], { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));
let ws; for (let i = 0; i < 50; i++) { try { const j = await (await fetch(`http://127.0.0.1:${port}/json`)).json(); const p = j.find(x => x.type === 'page'); if (p) { ws = new WebSocket(p.webSocketDebuggerUrl); break; } } catch {} await sleep(200); }
await new Promise(r => ws.onopen = r);
let id = 0; const pend = {}; ws.onmessage = ev => { const m = JSON.parse(ev.data); if (m.id && pend[m.id]) { pend[m.id](m); delete pend[m.id]; } };
const send = (method, params = {}) => new Promise(r => { const i = ++id; pend[i] = r; ws.send(JSON.stringify({ id: i, method, params })); });
await send('Page.enable'); await send('Page.navigate', { url });
await sleep(waitMs);
const t = await send('Runtime.evaluate', { expression: 'document.title' }); console.log(t.result?.result?.value);
const s = await send('Page.captureScreenshot', { format: 'png' }); fs.writeFileSync(out, Buffer.from(s.result.data, 'base64'));
ws.close(); ch.kill('SIGKILL'); try { fs.rmSync(`/tmp/brwtool/prof${port}`, { recursive: true, force: true }); } catch {} process.exit(0);
