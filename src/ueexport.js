import fs from 'node:fs'
import path from 'node:path'
import {fileURLToPath} from 'node:url'
import {strict as assert} from 'node:assert'
import * as T from 'three'
import {campus} from './campus.js'

const target=fileURLToPath(new URL('../UE/Content/CampusData/model.bin',import.meta.url))
const unit=new T.BoxGeometry()
const axes=[0,1,2]
function smooth(b){
 const g=new T.BufferGeometry()
 g.setAttribute('position',new T.BufferAttribute(b.p,3))
 g.setIndex(new T.BufferAttribute(b.i,1))
 g.computeVertexNormals()
 b.n=g.attributes.normal.array
}
function point(b,v){
 let i=v*3
 return [b.p[i],b.p[i+1],b.p[i+2],b.n[i],b.n[i+1],b.n[i+2],b.c[i],b.c[i+1],b.c[i+2]]
}
function empty(){return {p:[],c:[],n:[],i:[]}}
function append(b,v){
 b.p.push(v[0],v[1],v[2]);b.n.push(v[3],v[4],v[5]);b.c.push(v[6],v[7],v[8])
}
function corners(b,i,j){
 const lo=[Infinity,Infinity,Infinity],hi=[-Infinity,-Infinity,-Infinity]
 for(let v=i;v<j;v++)for(let a=0;a<3;a++){
  let q=b.p[v*3+a]
  if(q<lo[a])lo[a]=q
  if(q>hi[a])hi[a]=q
 }
 return [lo,hi]
}
// Preserve each window and moulding as a closed object even where it
// crosses cell boundaries. The split faces therefore have their own normals.
function putBox(b,lo,hi,shade){
 const first=b.p.length/3
 const {position,normal}=unit.attributes
 for(let v=0;v<24;v++){
  let k=3*v
  for(let a=0;a<3;a++){
   b.p.push((position.array[k+a]<0?lo:hi)[a])
   b.n.push(normal.array[k+a])
  }
  b.c.push(...shade[(position.array[k+1]<0)?0:1])
 }
 for(const j of unit.index.array)b.i.push(first+j)
}
function interpolate(a,b,t){
 return a.map((x,i)=>x+(b[i]-x)*t)
}
// For ornaments and angled elements, retain interpolated colour and normal.
function clip(poly,axis,at,sign){
 let out=[],prev=poly.at(-1)
 if(!prev)return out
 for(const p of poly){
  const x=sign*(prev[axis]-at),y=sign*(p[axis]-at)
  if(x<0&&y>0||x>0&&y<0)out.push(interpolate(prev,p,x/(x-y)))
  if(y>=0)out.push(p)
  prev=p
 }
 return out
}
function cut(b,{base,span}){
 const cells=new Map()
 const masses=[]
 const cell=(i,j,k)=>{
  const key=[i,j,k].join()
  if(!cells.has(key))cells.set(key,empty())
  return cells.get(key)
 }
 function visit(lo,hi,fn){
  const start=axes.map(a=>Math.floor((lo[a]-base[a]+1e-5)/span[a]))
  const end=axes.map(a=>Math.max(start[a],Math.floor((hi[a]-base[a]-1e-5)/span[a])))
  for(let i=start[0];i<=end[0];i++)for(let j=start[1];j<=end[1];j++)for(let k=start[2];k<=end[2];k++){
   const v=[i,j,k],a=v.map((n,d)=>base[d]+n*span[d])
   fn(()=>cell(i,j,k),a,a.map((x,d)=>x+span[d]),(start[0]===end[0]&&start[1]===end[1]&&start[2]===end[2]))
  }
 }
 function sliceBox(lo,hi,shade){
  visit(lo,hi,(get,a,d)=>{
   const l=axes.map(i=>Math.max(lo[i],a[i])),h=axes.map(i=>Math.min(hi[i],d[i]))
   if(h.every((q,i)=>q>l[i]+1e-5))putBox(get(),l,h,shade)
  })
 }
 const count=b.p.length/3
 for(let i=0,idx=0;i<count;){
  let j=i+1
  while(j<count && b.a[4*j+3]===b.a[4*i+3] && b.a[4*j]===b.a[4*i] && b.a[4*j+1]===b.a[4*i+1] && b.a[4*j+2]===b.a[4*i+2])j++
  let stop=idx
  while(stop<b.i.length && b.i[stop]<j)stop++
  const [lo,hi]=corners(b,i,j)
  let box=j-i===24 && stop-idx===36
  if(box)for(let v=i;v<j&&box;v++)for(let a=0;a<3;a++){
   const q=b.p[v*3+a]
   if(q!==lo[a]&&q!==hi[a])box=false
  }
  if(box){
   const shade=[]
   for(let v=i;v<j;v++)shade[b.p[3*v+1]===hi[1]?1:0]=Array.from(b.c.subarray(v*3,v*3+3))
   if(hi.every((q,a)=>q-lo[a]>3))masses.push({lo,hi,shade})
   else sliceBox(lo,hi,shade)
  }else{
   visit(lo,hi,(get,a,d,single)=>{
    if(single){
     const dest=get(),bias=dest.p.length/3-i
     for(let v=i;v<j;v++)append(dest,point(b,v))
     for(let q=idx;q<stop;q++)dest.i.push(b.i[q]+bias)
    }else{
     for(let q=idx;q<stop;q+=3){
      let poly=[point(b,b.i[q]),point(b,b.i[q+1]),point(b,b.i[q+2])]
      for(let t=0;t<3&&poly.length>2;t++){
       if(a[t]>lo[t]+1e-5)poly=clip(poly,t,a[t],1)
       if(d[t]<hi[t]-1e-5)poly=clip(poly,t,d[t],-1)
      }
      if(poly.length<3)continue
      const dest=get(),bias=dest.p.length/3
      for(const v of poly)append(dest,v)
      for(let n=1;n<poly.length-1;n++)dest.i.push(bias,bias+n,bias+n+1)
     }
    }
   })
  }
  idx=stop;i=j
 }
 // Replace solid filler boxes with display-model skins and floor plates.
 // The exterior stays on the exact original planes. Interior cut surfaces
 // use a more muted colour so fragments remain legible after separation.
 const slab=[[.225,.184,.155],[.416,.348,.298]]
 const proxy=cell(0,0,0);proxy.core=[];proxy.coreStart=proxy.i.length
 for(const {lo,hi,shade} of masses){
  const floorLo=lo.slice(),floorHi=hi.slice();floorLo[1]=hi[1]-.24

  for(const a of [0,2])for(const sign of [0,1]){
   const face=(sign?hi:lo)[a]
   const neighbour=masses.some(m=>Math.abs((sign?m.lo:m.hi)[a]-face)<.001&&axes.every(k=>k===a||Math.abs(m.lo[k]-lo[k])<.001&&Math.abs(m.hi[k]-hi[k])<.001))
   const p=lo.slice(),q=hi.slice()
   if(neighbour)continue
   if(sign)p[a]=floorHi[a]=face-.31
   else q[a]=floorLo[a]=face+.31
   proxy.core.push({lo:p,hi:q,shade,role:1});sliceBox(p,q,shade)
  }
  proxy.core.push({lo:floorLo,hi:floorHi,shade:slab,role:2});sliceBox(floorLo,floorHi,slab)
 }
 return [...cells.values()].filter(b=>b.i.length)
}

// Model-space partitioning. Actual wall skins and floor plates remain separate.
const destructible=t=>(t<=11||[18,19,22,24].includes(t)||t>=26&&t!==42)
function separate(b,tag){
  let seed=tag*471+301
  const rnd=()=>((seed=(Math.imul(seed,1664525)+1013904223)>>>0)/4294967296)
  let set=[],lookup=new Map(),side=new Map()
  const newPanel=(role,lo,hi)=>{
    const obj={...empty(),role,lo,hi}
    set.push(obj);return obj
  }
  let firstCore=b.coreStart??b.i.length
  for(let piece of (b.core||[])){
    const {lo,hi,role,shade}=piece
    const splits=axes.map(a=>{
      const d=hi[a]-lo[a]
      let n=d>7.3?Math.ceil(d/6.4):1
      return Array.from({length:n+1},(_,k)=>k===0?lo[a]:k===n?hi[a]:lo[a]+d*(k+(rnd()-.5)*.34)/n)
    })
    for(let i=1;i<splits[0].length;i++)for(let j=1;j<splits[1].length;j++)for(let k=1;k<splits[2].length;k++){
      const l=[splits[0][i-1],splits[1][j-1],splits[2][k-1]]
      const h=[splits[0][i],splits[1][j],splits[2][k]]
      const obj=newPanel(role,l,h)
      putBox(obj,l,h,shade)
      for(let u=Math.floor((l[0]-2.1)/5);u<=Math.floor((h[0]+2.1)/5);u++)
      for(let v=Math.floor((l[2]-2.1)/5);v<=Math.floor((h[2]+2.1)/5);v++){
        let id=u*2000+v
        if(!lookup.has(id))lookup.set(id,[])
        lookup.get(id).push(obj)
      }
    }
  }
  const L=6.44,Z=4.35
  function address(x,y,z,nY){
    let best=null,dist=4.2
    for(let c of (lookup.get(Math.floor(x/5)*2000+Math.floor(z/5))||[])){
      const l=c.lo,h=c.hi
      let dx=Math.max(l[0]-x,x-h[0],0),dy=Math.max(l[1]-y,y-h[1],0),dz=Math.max(l[2]-z,z-h[2],0)
      let d=dx*dx+dy*dy+dz*dz+(c.role===2&&nY<.7?.53:0)
      if(d<dist){dist=d;best=c}
    }
    if(best)return best
    let id=[Math.floor(x/L),Math.floor(y/Z),Math.floor(z/L)].join()
    if(!side.has(id))side.set(id,newPanel(3))
    return side.get(id)
  }
  function part(a,c,d,lvl){
    let x=(a[0]+c[0]+d[0])/3,y=(a[1]+c[1]+d[1])/3,z=(a[2]+c[2]+d[2])/3
    let lengths=axes.map(ax=>(Math.max(a[ax],c[ax],d[ax])-Math.min(a[ax],c[ax],d[ax]))/(ax===1?Z:L))
    let len=Math.max(...lengths)
    if(lvl<15&&len>.94){
      let ax=lengths.indexOf(len),lo=Math.min(a[ax],c[ax],d[ax]),hi=Math.max(a[ax],c[ax],d[ax])
      let boundary=(lo+hi)*.5,step=ax===1?Z:L,grid=Math.round(boundary/step)*step
      if(grid>lo+.15*(hi-lo)&&grid<hi-.15*(hi-lo))boundary=grid
      for(let t of [-1,1]){
        let poly=clip([a,c,d],ax,boundary,t)
        for(let k=1;k<poly.length-1;k++)part(poly[0],poly[k],poly[k+1],lvl+1)
      }
      return
    }
    const g=address(x,y,z,Math.abs(a[4]))
    if(!g.reindex)g.reindex=new Map()
    for(let v of [a,c,d]){
      let i=g.reindex.get(v)
      if(i===undefined){i=g.p.length/3;append(g,v);g.reindex.set(v,i)}
      g.i.push(i)
    }
  }
  const verts=[]
  const pt=k=>verts[k]??=point(b,k)
  for(let i=0;i<firstCore;i+=3)part(pt(b.i[i]),pt(b.i[i+1]),pt(b.i[i+2]),0)
  for(let o of set){
    delete o.reindex
    if(!o.lo)[o.lo,o.hi]=corners(o,0,o.p.length/3)
    const lengths=axes.map(a=>o.hi[a]-o.lo[a])
    if(o.role===3 && lengths[1]<.87 && lengths[0]>2.&&lengths[2]>2.)o.role=4
  }
  return set.filter(s=>s.i.length>0)
}
function header(fd,b,tag,batch){
 const ab=Buffer.alloc(32);ab.writeInt32LE(b.role??0,0);ab.writeInt32LE(batch,4)
 let [l,h]=b.lo?[b.lo,b.hi]:corners(b,0,b.p.length/3)
 const vv=new Float32Array(ab.buffer,ab.byteOffset+8,6)
 vv.set([(225-(l[2]+h[2])*.5)*100,((l[0]+h[0])*.5-325)*100,(l[1]+h[1])*50,(h[2]-l[2])*50,(h[0]-l[0])*50,(h[1]-l[1])*50])
 fs.writeSync(fd,ab);encode(fd,b,tag)
}


function encode(fd,b,id){
 const nv=b.p.length/3,ni=b.i.length
 assert(nv>0&&ni>0&&ni%3===0)
 const [low,high]=corners(b,0,nv)
 const mid=low.map((x,j)=>(x+high[j])*.5)
 const size=low.map((x,j)=>high[j]-x)

 const mem=Buffer.allocUnsafe(36+36*nv+4*ni)
 mem.writeInt32LE(id,0)
 const vv=new Float32Array(mem.buffer,mem.byteOffset+4,6)
 vv.set([(225-mid[2])*100,(mid[0]-325)*100,mid[1]*100,size[2]*50,size[0]*50,size[1]*50])
 mem.writeInt32LE(nv,28);mem.writeInt32LE(ni,32)
 const data=new Float32Array(mem.buffer,mem.byteOffset+36,nv*9)
 for(let v=0;v<nv;v++){
  let q=v*3,k=v*9
  data[k]=(mid[2]-b.p[q+2])*100
  data[k+1]=(b.p[q]-mid[0])*100
  data[k+2]=(b.p[q+1]-mid[1])*100
  const d=Math.hypot(b.n[q],b.n[q+1],b.n[q+2])
  data[k+3]=d?-b.n[q+2]/d:0
  data[k+4]=d?b.n[q]/d:0
  data[k+5]=d?b.n[q+1]/d:1
  data[k+6]=b.c[q];data[k+7]=b.c[q+1];data[k+8]=b.c[q+2]
 }
 const ix=new Uint32Array(mem.buffer,mem.byteOffset+36+36*nv,ni)
 ix.set(b.i)
 assert.equal(fs.writeSync(fd,mem),mem.length)
}

// Spatial bins only accelerate picking. The runtime clips triangles directly and
// never detaches a whole bin. Every visible surface uses the same data layout.
const shells=new Set('west north east hall annex rear middle main art library gym'.split(' '))
const names='west north east hall annex rear middle bridge main art library base roads garden grove woods parking canopy gate plaza stadium stands courts gym helm westB westC westLink northB northLink northC eastB eastC eastLink middleB link331N link331S link515.5N link515.5S linkL linkR gymCourt gymB gymLink'.split(' ')
let map={},count=0,batch=0
fs.mkdirSync(path.dirname(target),{recursive:true})
// The distant mesh is optional. Each coarse crown fits the extents of its own
// full-detail sibling. Trunks and poles keep their original indexed geometry.
const reduced=target.replace('model.bin','foliage.bin')
const fdLow=fs.openSync(reduced+'.tmp','w'),lowHeader=Buffer.alloc(4)
fs.writeSync(fdLow,lowHeader)
let nr=0,coarseTriangles=0
const corners20=new T.IcosahedronGeometry(1,0).getAttribute('position')
function canopy(tile,u){
 const mid=tile.p.length/3,cos=Math.cos(u.turn*6.283),sin=Math.sin(u.turn*6.283)
 const points=new Map()
 for(let k=0;k<corners20.count;k++){
  let a=corners20.getX(k),b=corners20.getY(k),c=corners20.getZ(k)
  const id=Math.round(a*100)+Math.round(b*100)*301+Math.round(c*100)*301*301
  if(!points.has(id)){
   points.set(id,mid+points.size)
   const dx=cos*a+sin*c,dz=cos*c-sin*a
   const scale=1.035+.065*Math.cos(k*1.77+u.turn*7.95)
   let f=(.67+.35*b)*(.83+.27*u.turn)
   let normal=new T.Vector3(dx/u.w,b/u.h,dz/u.d).normalize()
   append(tile,[u.x+dx*u.w*scale,u.y+b*u.h*scale,u.z+dz*u.d*scale,
    normal.x,normal.y,normal.z,u.col[0]*f,u.col[1]*f*.95,u.col[2]*f*.96])
  }
  tile.i.push(points.get(id))
 }
}
let fd=fs.openSync(target+'.tmp','w'),lead=Buffer.alloc(4)
fs.writeSync(fd,lead)
for(let [name,b] of Object.entries(campus())){
 const tag=names.indexOf(name)+1;assert(tag>0,name)
 smooth(b)
 if(shells.has(name)||[26,27,29,31,32,33,35,43].includes(tag))b=cut(b,{base:[-100,-100,-100],span:[1500,1500,1500]})[0]
 if(destructible(tag)){
   const panels=separate(b,tag),batches=new Map()
   let triangles=0,walls=0,floors=0
   for(let panel of panels){
     const key=Math.floor((panel.lo[0]+panel.hi[0])/38)*2048+Math.floor((panel.lo[2]+panel.hi[2])/38)
     if(!batches.has(key))batches.set(key,batch++)
     header(fd,panel,tag,batches.get(key));count++;triangles+=panel.i.length/3
     if(panel.role===1)walls++
     if(panel.role===2)floors++
   }
   map[name]={tag,tiles:panels.length,triangles,walls,floors,batches:batches.size,bounds:corners(b,0,b.p.length/3)}
   console.log(name,panels.length,walls,floors,triangles)
   continue
 }
 const plants=(tag===15||tag===16)
 const collapsed=plants?new Map():null
 const owner=plants?new Int32Array(b.p.length/3):null
 if(plants)for(const spray of b.sprays){
  collapsed.set(spray.start+1,spray)
  owner.fill(spray.start+1,spray.start,spray.start+122)
 }
 const bins=new Map()
 for(let i=0;i<b.i.length;i+=3){
  let a=b.i[i]*3,c=b.i[i+1]*3,d=b.i[i+2]*3
  let sz=name==='base'?1600:((name==='woods'||name==='grove')?39:26)
  let x=Math.floor((b.p[a]+b.p[c]+b.p[d])/(3*sz)),z=Math.floor((b.p[a+2]+b.p[c+2]+b.p[d+2])/(3*sz))
  let key=x+z*1000
  if(plants){
   let k=b.i[i]*4;key=Math.floor(b.a[k]/sz)+1000*Math.floor(b.a[k+2]/sz)
  }
  if(!bins.has(key))bins.set(key,[])
  bins.get(key).push(i)
 }
 let triangles=0
 for(let arr of bins.values()){
  const tile=empty(),index=new Map()
  for(let t of arr)for(let j=0;j<3;j++){
   let k=b.i[t+j]
   if(!index.has(k)){index.set(k,tile.p.length/3);append(tile,point(b,k))}
   tile.i.push(index.get(k))
  }
  if(plants){
   const coarse=empty(),seen=new Map(),built=new Set()
   for(let t of arr){
    const key=owner[b.i[t]]
    if(key){
     if(!built.has(key)){canopy(coarse,collapsed.get(key));built.add(key)}
     continue
    }
    for(let j=0;j<3;j++){
     const k=b.i[t+j]
     if(!seen.has(k)){seen.set(k,coarse.p.length/3);append(coarse,point(b,k))}
     coarse.i.push(seen.get(k))
    }
   }
   assert(coarse.p.every(Number.isFinite))
   coarseTriangles+=coarse.i.length/3
   header(fdLow,coarse,tag,batch)
   nr++
  }
  header(fd,tile,tag,batch++);count++;triangles+=tile.i.length/3
 }
 map[name]={tag,tiles:bins.size,triangles,bounds:corners(b,0,b.p.length/3)}
}
lowHeader.writeInt32LE(nr);fs.writeSync(fdLow,lowHeader,0,4,0);fs.closeSync(fdLow)
fs.renameSync(reduced+'.tmp',reduced)
console.log('Distant vegetation',nr,'batches',coarseTriangles,'triangles')
lead.writeInt32LE(count);fs.writeSync(fd,lead,0,4,0);fs.closeSync(fd)
fs.renameSync(target+'.tmp',target)
fs.writeFileSync('work/groups.json',JSON.stringify(map,null,1))
console.log(count,'nodes',batch,'batches',Object.keys(map).length,'groups')
