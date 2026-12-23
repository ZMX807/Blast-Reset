import * as T from 'three'
import type from './type.json' with {type:'json'}
export const parts={}
let pack,seed=1729
export function rand(){return (seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296}
export function group(id){pack=parts[id]??={p:[],c:[],a:[],i:[]}}
let boxG=new T.BoxGeometry(),sphere=new T.IcosahedronGeometry(1,0),sphere2=new T.IcosahedronGeometry(1,1),ct={},tmp=new T.Vector3(),rot=new T.Euler(),colors={},m=new T.Matrix4()
function color(c){return colors[c]??=new T.Color(c)}
export function add(g,x,y,z,w,h,d,c,ry=0,rx=0,rz=0){
 const {p,i,a,c:clr}=pack,j=p.length/3,pt=g.attributes.position,idx=g.index,r=rand(),cc=color(c),shade=.966+.034*r
 const s=Math.max(w,h,d),spin=rx||ry||rz
 if(spin)m.makeRotationFromEuler(rot.set(rx,ry,rz,'YXZ'))
 for(let k=0;k<pt.count;k++){
  tmp.fromBufferAttribute(pt,k);tmp.x*=w;tmp.y*=h;tmp.z*=d;if(spin)tmp.applyMatrix4(m)
  p.push(x+tmp.x,y+tmp.y,z+tmp.z);a.push(x,y,z,r+Math.floor(Math.min(150,s)))
  const q=shade*(tmp.y<-.24*h&&h>1?.845:1);clr.push(cc.r*q,cc.g*q,cc.b*q)
 }
 if(idx)for(let k=0;k<idx.count;k++)i.push(j+idx.array[k]);else for(let k=0;k<pt.count;k++)i.push(j+k)
}
export function box(x,y,z,w,h,d,c,ry,rx,rz){add(boxG,x,y,z,w,h,d,c,ry,rx,rz)}
// Round, irregular crown cores with short sprays around their silhouettes.
// Consume the original single instance random value to retain all tree positions.
const patch=(()=>{
 const pos=sphere2.attributes.position,points=[],faces=[],remap=new Map()
 for(let j=0;j<pos.count;j++){
  let xyz=[pos.getX(j),pos.getY(j),pos.getZ(j)]
  const key=xyz.map(v=>Math.round(v*1000)).join(',')
  if(!remap.has(key)){remap.set(key,points.length);points.push(xyz)}
  faces.push(remap.get(key))
 }
 return {points,faces}
})()
function leaves(x,y,z,w,h,d,c){
 const {p,i,a,c:clr}=pack,now=rand(),center=p.length/3,cc=color(c)
 // Keep one record for the secondary render mesh. No extra random draws.
 ;(pack.sprays??=[]).push({start:center,x,y,z,w,h,d,col:[cc.r,cc.g,cc.b],turn:now})
 let state=(now*4294967295)|0
 const R=()=>((state=(Math.imul(state,1664525)+1013904223)>>>0)/4294967296)
 const r0=now+Math.floor(Math.max(w,h,d)),angle=now*6.2832,S=Math.sin(angle),C=Math.cos(angle)
 const grey=cc.r*.26+cc.g*.62+cc.b*.12
 const sun=.75+R()*.20
 const base=[.83*cc.r+.17*grey,.80*cc.g+.20*grey,.65*cc.b+.35*grey]
 function v(u,t,r,g,l){
  p.push(x+w*(u*C+r*S),y+h*t,z+d*(r*C-u*S))
  a.push(x,y,z,r0)
  let delta=(.63+.42*Math.max(-.6,t))*g*sun
  clr.push(base[0]*delta*l,base[1]*delta,base[2]*delta*(2-l))
 }
 for(const [u,t,q] of patch.points){
  let rad=.75+R()*.245
  v(u*rad,t*rad,q*rad,.71+R()*.66,.88+R()*.25)
 }
 for(let j of patch.faces)i.push(center+j)
 // Branch sprays grow out of the crown instead of billboarding toward the camera.
 for(let j=0;j<16;j++){
  const theta=j*2.399963+now,fall=.986-j*.123,zr=Math.sqrt(1-fall*fall)
  const dx=Math.cos(theta),dz=Math.sin(theta),u=zr*dx,t=fall,r=zr*dz
  let rad=.92+.26*R(),l=.89+.23*R(),n=p.length/3,s=.105+.15*R()
  function br(rho,side,heave,val){v(rho*u-side*dz-heave*t*dx,rho*t+heave*zr,rho*r+side*dx-heave*t*dz,val,l)}
  br(.63,0,-.16,.81);br(rad-.1,-s,.07,.89);br(rad,0,.01,1.2)
  br(rad-.028,s,.13,1.1);br(rad+.043,.053,.22+R()*.14,1.38)
  i.push(n,n+1,n+2,n,n+2,n+3,n+1,n+4,n+2,n+2,n+4,n+3)
 }
}
export function ball(x,y,z,w,h,d,c,big=false){
 if(pack===parts.woods||pack===parts.grove)leaves(x,y,z,w,h,d,c)
 else add(big?sphere2:sphere,x,y,z,w,h,d,c)
}

export function cyl(x,y,z,r,h,c,n=12,rz=0,rx=0){add(ct[n]??=new T.CylinderGeometry(1,1,1,n),x,y,z,r,h,r,c,0,rx,rz)}
export function tri(a,b,c,t){let i=pack.p.length/3,cc=color(t),r=rand(),x=(a[0]+b[0]+c[0])/3,y=(a[1]+b[1]+c[1])/3,z=(a[2]+b[2]+c[2])/3
 for(let v of [a,b,c]){pack.p.push(...v);pack.a.push(x,y,z,r+Math.min(150,Math.floor(Math.max(Math.hypot(a[0]-b[0],a[2]-b[2]),Math.hypot(a[0]-c[0],a[2]-c[2])))));pack.c.push(cc.r,cc.g,cc.b)}pack.i.push(i,i+1,i+2)}
const glyphs={}
export function glyph(ch){
 if(glyphs[ch])return glyphs[ch]
 let ps=new T.ShapePath(),txt=type[1][ch].match(/[A-Za-z]|-?\d+(?:\.\d+)?/g),x=0,y=0,k=0,next=()=>+txt[k++]/type[0]
 let prev;while(k<txt.length){let op=/[A-Za-z]/.test(txt[k])?txt[k++]:prev;prev=op==="M"?"L":op;switch(op){
 case'M':ps.moveTo(x=next(),y=next());break
 case'L':ps.lineTo(x=next(),y=next());break
 case'H':ps.lineTo(x=next(),y);break
 case'V':ps.lineTo(x,y=next());break
 case'Q':ps.quadraticCurveTo(next(),next(),x=next(),y=next());break
 case'Z':case'z':ps.currentPath.closePath();break
 default:throw Error(op)
 }}
 let g=new T.ExtrudeGeometry(ps.toShapes(false),{depth:.05,bevelEnabled:false,curveSegments:2});g.center();return glyphs[ch]=g
}
export function label(str,x,y,z,size,step,c,ry=0,vertical=false){
 Array.from(str).forEach((ch,i)=>{let d=(i-(str.length-1)/2)*step;add(glyph(ch),x+(vertical?0:Math.cos(ry)*d),y-(vertical?d:0),z-(vertical?0:Math.sin(ry)*d),size,size,size,c,ry)})
}
export function finish(){for(let b of Object.values(parts)){for(let k of ['p','c','a','i'])b[k]=k==='i'?new Uint32Array(b[k]):new Float32Array(b[k])}return parts}
export const api={box,ball,cyl,tri,group}
