const fs=require('fs');
const src=fs.readFileSync(''+(process.env.NGON_JS||'reference/ngon-baseline/simulation.js')+'','utf8').split('\n');
const grab=(a,b)=>src.slice(a-1,b).join('\n');
// find ranges
const find=(re,from=0)=>{for(let i=from;i<src.length;i++) if(re.test(src[i])) return i+1; throw re};
const sightStart=find(/^    sight: \{/), drawStart=find(/^    draw: \{/);
const sightCode=grab(sightStart,drawStart-1).replace(/^    sight:/,'sight:');
const clStart=find(/^    checkLineIntersection\(v1, v1End/); const clEnd=find(/^    constructMouseDownPosition/);
const clCode=grab(clStart,clEnd-1);
const preStart=find(/^        lineOfSightPrecalculation\(\)/); const preEnd=find(/^        drawMapPath\(\) \{ \}/);
const preCode=grab(preStart,preEnd-1);
let map=[];
const RM=require('../reference/ngon-baseline/matter.min.js');   // the real Query.ray: a 1e-100 rectangle by SAT against Matter bodies built from the pieces (turn 450; was a segment test)
const asBody=o=>o.__b||(o.__b=(()=>{const c=RM.Vertices.centre(o.vertices);return RM.Body.create({position:{x:c.x,y:c.y},vertices:o.vertices.map(p=>({x:p.x,y:p.y})),isStatic:true})})());
const Matter={Query:{ray(bodies,a,b){const bs=bodies.map(asBody);return RM.Query.ray(bs,a,b).map(c=>bodies[bs.indexOf(c.body)])}}};
const simulation=eval('(()=>{ const o={'+clCode.replace(/,\s*$/,'')+',\n'+sightCode.replace(/,\s*$/,'')+',\n'+preCode.replace(/,\s*$/,'')+'}; return o})()');
globalThis.simulation=simulation; globalThis.Matter=Matter;
simulation.sight=simulation.sight; // sight object
simulation.lineOfSightPrecalculation=simulation.lineOfSightPrecalculation;
const scen=JSON.parse(fs.readFileSync(process.argv[2],'utf8'));
const out=[];
for(const s of scen){
  map=s.map.map(v=>({vertices:v.map(p=>({x:p[0],y:p[1]}))})); globalThis.map=map;
  simulation.sight.intersectMap=[];
  // lineOfSightPrecalculation refers to simulation.sight
  const pre=simulation.lineOfSightPrecalculation.call(simulation);
  const r={name:s.name,im:simulation.sight.intersectMap.map(o=>o.vertices.map(p=>[p.x,p.y]))};
  if(s.pos){const v=simulation.sight.circleLoS({x:s.pos[0],y:s.pos[1]},s.radius);r.los=v.map(p=>[p.x,p.y]);}
  out.push(r);
}
console.log(JSON.stringify(out));
