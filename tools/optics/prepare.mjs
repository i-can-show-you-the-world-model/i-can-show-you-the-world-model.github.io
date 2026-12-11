// Convert the Menagerie visual meshes into a compact intermediate for the offline renderer.
// Usage: node prepare.mjs /path/to/franka_emika_panda scratch-directory
import {readFileSync, writeFileSync, mkdirSync} from 'node:fs';
import {join} from 'node:path';

const [source, out] = process.argv.slice(2);
mkdirSync(out, {recursive:true});
const identity = [1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1];
function multiply(a,b) {
  return Array.from({length:16},(_,i)=>[0,1,2,3].reduce((s,k)=>s+a[(i>>2)*4+k]*b[k*4+i%4],0));
}
function local(pos,[w,x,y,z]) {
  const d=2/(w*w+x*x+y*y+z*z);
  return [1-d*(y*y+z*z),d*(x*y-w*z),d*(x*z+w*y),pos[0],
    d*(x*y+w*z),1-d*(x*x+z*z),d*(y*z-w*x),pos[1],
    d*(x*z-w*y),d*(y*z+w*x),1-d*(x*x+y*y),pos[2],0,0,0,1];
}
function rz(a) {return local([0,0,0],[Math.cos(a/2),0,0,Math.sin(a/2)]);}
const parts=[], stack=[], geometries=[];
const xml=readFileSync(join(source,'panda.xml'),'utf8').split('<worldbody>')[1].split('</worldbody>')[0];
for (const [tag] of xml.matchAll(/<\/?(?:body|geom)\b[^>]*>/g)){
  const attr=Object.fromEntries([...tag.matchAll(/([\w]+)="([^"]*)"/g)].map(x=>[x[1],x[2]]));
  if(tag.startsWith('</body')) {stack.pop();continue;}
  if(tag.startsWith('<body')){
    const values=(v)=>v.split(/\s+/).map(Number);
    const p={name:attr.name,parent:stack.at(-1),base:local(values(attr.pos??'0 0 0'),values(attr.quat??'1 0 0 0'))};
    stack.push(parts.length); parts.push(p);
  } else if(attr.class==='visual') geometries.push({link:stack.at(-1),...attr});
}
const mat={white:0,off_white:1,black:2,light_blue:3,green:3};
const triangles=[];
for(const geom of geometries){
  const v=[null], n=[null];
  for(const line of readFileSync(join(source,'assets',geom.mesh+'.obj'),'utf8').split('\n')){
    if(line.startsWith('v '))v.push(line.trim().split(/\s+/).slice(1,4).map(Number));
    if(line.startsWith('vn '))n.push(line.trim().split(/\s+/).slice(1,4).map(Number));
    if(!line.startsWith('f ')) continue;
    const face=line.trim().split(/\s+/).slice(1).map(token=>token.split('/').map(Number));
    for(let i=1;i<face.length-1;i++){
      triangles.push(geom.link,mat[geom.material]);
      for(const [vi,,ni] of [face[0],face[i],face[i+1]])triangles.push(...v[vi],...(n[ni]??[0,0,0]));
    }
  }
}
writeFileSync(join(out,'triangles.bin'),Buffer.from(new Float32Array(triangles).buffer));
const hand=parts.findIndex(p=>p.name==='hand');
function forward(q2,q4){
  const q=[0,q2,0,q4,0,q2-q4,Math.PI/4];
  const pose=[];
  for(const p of parts){
    let m=multiply(pose[p.parent]??identity,p.base);
    if(/^link[1-7]$/.test(p.name))m=multiply(m,rz(q[Number(p.name.at(-1))-1]));
    if(p.name.endsWith('_finger'))m=multiply(m,local([0,.012,0],[1,0,0,0]));
    pose.push(m);
  }
  return pose;
}
const rest=forward(-.48,-2.02)[hand];
const gravity=9.81,period=.53,restitution=.79;
// At impact v_after-u = -e*(v_before-u). A sinusoidal paddle has this upward speed at contact.
const paddleAmplitude=gravity*period/2*(1-restitution)/(1+restitution)*period/(2*Math.PI);
const poses=[];
for(let k=0;k<9;k++){
  const height=paddleAmplitude*(k/4-1);
  let a=-.48,b=-2.02;
  for(let j=0;j<5;j++){
    const h=forward(a,b)[hand], ha=forward(a+.0001,b)[hand], hb=forward(a,b+.0001)[hand];
    const ex=rest[3]-h[3],ez=rest[11]+height-h[11];
    const ax=(ha[3]-h[3])*1e4,az=(ha[11]-h[11])*1e4,bx=(hb[3]-h[3])*1e4,bz=(hb[11]-h[11])*1e4;
    const det=ax*bz-az*bx;
    a+=(ex*bz-ez*bx)/det; b+=(ez*ax-ex*az)/det;
  }
  poses.push(...forward(a,b).flat());
}
writeFileSync(join(out,'poses.bin'),Buffer.from(new Float32Array(poses).buffer));
writeFileSync(join(out,'scene.txt'),[parts.length,hand,rest[3],rest[7],rest[11],period,paddleAmplitude].join(' '));
