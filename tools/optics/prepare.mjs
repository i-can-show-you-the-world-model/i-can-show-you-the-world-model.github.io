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
function forward(q2,q4,pitch=0){
  const q=[0,q2,0,q4,0,q2-q4+pitch,Math.PI/4];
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
const frames=144, period=.47, halfTravel=.147, radius=.028, g=9.81, restitution=.79;
const vx=2*halfTravel/period, vz=g*period/2;
const tilt=Math.atan2(vx,vz);
const planeSpeed=Math.hypot(vx,vz)*(1-restitution)/(1+restitution);
const amplitude=planeSpeed/Math.cos(tilt)*period/(2*Math.PI);
const midX=rest[3]+.153, contactZ=rest[11]-.0985+radius;
const angleOf = m => Math.atan2(-m[2],-m[10]);
const pitchSign=Math.sign(angleOf(forward(-.48,-2.02,.001)[hand])-angleOf(rest));
function blade(m){
  return [m[3]+m[0]*.153+m[2]*.0985,m[11]+m[8]*.153+m[10]*.0985];
}
const poses=[], shots=[];
for(let k=0;k<frames;k++){
  // Begin ten frames before impact so the poster and first video frame agree.
  const phase=(k+62)/72, flight=Math.floor(phase), u=phase-flight;
  const direction=flight%2===0?1:-1;
  const cosine=direction*Math.cos(Math.PI*u), angle=tilt*cosine;
  const x=midX-halfTravel*cosine-radius*Math.sin(angle);
  const z=contactZ-radius*Math.cos(angle)+amplitude*Math.sin(2*Math.PI*u);
  let a=-.48,b=-2.02;
  for(let j=0;j<8;j++){
    const point=(a,b)=>blade(forward(a,b,pitchSign*angle)[hand]);
    const [px,pz]=point(a,b),[xa,za]=point(a+.0001,b),[xb,zb]=point(a,b+.0001);
    const ax=(xa-px)*1e4,az=(za-pz)*1e4,bx=(xb-px)*1e4,bz=(zb-pz)*1e4;
    const det=ax*bz-az*bx;
    a+=((x-px)*bz-(z-pz)*bx)/det; b+=((z-pz)*ax-(x-px)*az)/det;
  }
  const pose=forward(a,b,pitchSign*angle),h=pose[hand],[px,pz]=blade(h);
  if(Math.hypot(px-x,pz-z)>1e-5 || Math.abs(angleOf(h)-angle)>1e-5 || a < -1.7628 || a>1.7628 || b>-.0698 || b < -3.0718)
    throw Error('Unreachable paddle pose in frame '+k);
  const ball=t=>[midX+direction*halfTravel*(2*t-1),rest[7],contactZ+.5*g*period*period*t*(1-t)];
  // The last forecast is the next impact. All three positions are fixed in world space.
  const predictions=[.66,.83,1].flatMap(t=>[...ball(t),Math.min(1,Math.max(0,(t-u)/.035))]);
  shots.push(u,...ball(u),...predictions);
  poses.push(...pose.flat());
}
writeFileSync(join(out,'poses.bin'),Buffer.from(new Float32Array(poses).buffer));
writeFileSync(join(out,'shots.bin'),Buffer.from(new Float32Array(shots).buffer));
writeFileSync(join(out,'scene.txt'),[parts.length,hand,frames,radius].join(' '));
