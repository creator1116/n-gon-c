// tlinat's maze (level.js:30678-30741), run verbatim under node with Math.random replaced by the draw formula the
// headless test uses: d(k) = ((k * 7919 + 13) % 1000) / 1000. Prints the rect count, a checksum and the first rects.
// Usage: node tools/tlinat_maze_ref.js reference/ngon-baseline/level.js   (turn 356)
const fs = require("fs");
const src = fs.readFileSync(process.argv[2], "utf8").split("\n");
const start = src.findIndex((l, i) => i > 30000 && l.trim() === "function (e, t, o, l, a) {");
let end = start; while (!src[end].trim().startsWith("}(1e4, -1e3, 1e4, 1e4, 50)")) end++;
const body = src.slice(start, end).join("\n") + "\n}";
const rects = [];
const spawn = { mapRect: (x, y, w, h) => rects.push([x, y, w, h]) };
let k = 0;
Math.random = () => ((k++ * 7919 + 13) % 1000) / 1000;
const f = new Function("spawn", "return (" + body + ")")(spawn);
f(1e4, -1e3, 1e4, 1e4, 50);
let sum = 0;
rects.forEach(([x, y, w, h], i) => { sum += (x * 1 + y * 3 + w * 7 + h * 11) * ((i % 13) + 1); });
console.log(JSON.stringify({ n: rects.length, draws: k, sum, first: rects.slice(0, 3), last: rects.slice(-5) }));
