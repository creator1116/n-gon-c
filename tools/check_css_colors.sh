#!/bin/sh
# Every literal colour in n-gon's JS, parsed by the port's css_color(), against the CSS rules (turn 335).
# usage: tools/check_css_colors.sh [reference/ngon-baseline]
set -e
REF=${1:-reference/ngon-baseline}; T=$(mktemp -d)
grep -ohE "[\"'\`](#[0-9a-fA-F]{3,8}|(rgba?|hsla?)\([^()\$\"'\`]*\)|transparent|black|white|red|gray|orange|indianred|crimson|lightgreen|darkred|cornflowerblue)[\"'\`]" "$REF"/*.js \
  | sed 's/^.//;s/.$//' | sort -u | sed 's/\\/\\\\/g;s/"/\\"/g;s/^/"/;s/$/",/' > "$T/styles.inc"
printf '#include "render.h"\n#include <stdio.h>\nstatic const char *S[] = {\n#include "styles.inc"\n};\nint main(void) { for (size_t i = 0; i < sizeof S / sizeof *S; i++) printf("%%08x %%s\\n", css_color(S[i]), S[i]); return 0; }\n' > "$T/t.c"
cc -std=c99 -w -Isrc -I"$T" $(sdl2-config --cflags) -o "$T/t" "$T/t.c" src/render_sdl.c src/simulation.c src/storage.c src/zenith.c src/matter.c src/engine.c \
  src/physics.c src/player.c src/level.c src/bullet.c src/tech.c src/mob.c src/spawn.c src/powerup.c src/lore.c $(sdl2-config --libs) -lm
"$T/t" | node -e "
const L=require('fs').readFileSync(0,'utf8').trim().split('\n');let bad=0;
const named={black:'000000ff',white:'ffffffff',transparent:'00000000',red:'ff0000ff',gray:'808080ff',orange:'ffa500ff',indianred:'cd5c5cff',crimson:'dc143cff',lightgreen:'90ee90ff',darkred:'8b0000ff',cornflowerblue:'6495edff'};
function hsl(h,s,l){h=((h%360)+360)%360;s=Math.min(1,Math.max(0,s/100));l=Math.min(1,Math.max(0,l/100));const k=n=>(n+h/30)%12,a=s*Math.min(l,1-l),f=n=>l-a*Math.max(-1,Math.min(k(n)-3,Math.min(9-k(n),1)));return [f(0),f(8),f(4)].map(x=>x*255)}
for(const ln of L){const i=ln.indexOf(' ');const got=ln.slice(0,i),s=ln.slice(i+1).trim();let r,g,b,a=1,m;
 if(named[s]){if(got!==named[s]){bad++;console.log('MISMATCH',ln,'want',named[s])}continue}
 if(m=s.match(/^#([0-9a-f]+)\$/i)){let h=m[1];if(h.length<=4)h=[...h].map(c=>c+c).join('');[r,g,b]=[0,2,4].map(k=>parseInt(h.slice(k,k+2),16));a=h.length==8?parseInt(h.slice(6,8),16)/255:1}
 else if(m=s.match(/^rgba?\(([^)]*)\)\$/i)){const p=m[1].split(/[ ,\/]+/).filter(Boolean).map(Number);[r,g,b]=p;a=p.length>3?p[3]:1}
 else if(m=s.match(/^hsla?\(([^)]*)\)\$/i)){const p=m[1].replace(/%|deg/g,'').split(/[ ,\/]+/).filter(Boolean).map(Number);[r,g,b]=hsl(p[0],p[1],p[2]);a=p.length>3?p[3]:1}
 if([r,g,b,a].some(x=>x===undefined||isNaN(x)))continue;   // a template fragment, not a colour
 const want=[r,g,b].map(x=>Math.max(0,Math.min(255,Math.round(x))).toString(16).padStart(2,'0')).join('')+Math.max(0,Math.min(255,Math.round(a*255))).toString(16).padStart(2,'0');
 if(Math.max(...[0,2,4,6].map(k=>Math.abs(parseInt(got.slice(k,k+2),16)-parseInt(want.slice(k,k+2),16))))>1){bad++;console.log('MISMATCH',ln,'want',want)}}
console.log('colours checked',L.length,'| mismatches',bad);process.exit(bad?1:0)"
rm -rf "$T"
