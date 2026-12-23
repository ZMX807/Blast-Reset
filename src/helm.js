// The school photograph 《春启航向》, reference/web/6738_7.jpg.
// Coordinates below are metres above the corridor pavement. South is +Z.
import * as T from 'three'
import {group,add,glyph,tri} from './mesh.js'

const pi=Math.PI, sin=Math.sin, cos=Math.cos
const X=423.5, Y=.23, Z=145
const black='#242126', bronze='#373032', patina='#514640', edge='#756255', rubbed='#9e886e'
const block=new T.BoxGeometry(), stud=new T.SphereGeometry(1,10,6)
const lathe=(profile,n=16)=>new T.LatheGeometry(profile.map(([h,r])=>new T.Vector2(r,h)),n)
function relief(shape,depth,bevel=.004){
 const geo=new T.ExtrudeGeometry(shape,{curveSegments:8,depth:depth-2*bevel,bevelEnabled:true,
    bevelSegments:1,bevelSize:bevel,bevelThickness:bevel})
 return geo.translate(0,0,bevel-depth/2)
}
function polygon(points){
 const s=new T.Shape(points.map(([x,y])=>new T.Vector2(x,y)))
 s.closePath()
 return s
}
function plaque(w,h,d,b=.005){
 const x=w/2-b,y=h/2-b
 return relief(polygon([[-x,-y],[x,-y],[x,y],[-x,y]]),d,b)
}
function cord(points,r,steps=12,sides=6){
 const curve=new T.CatmullRomCurve3(points.map(([x,y,z=0])=>new T.Vector3(x,y,z)))
 return new T.TubeGeometry(curve,steps,r,sides,false)
}
function put(geo,x,y,z,c,rx=0,rz=0){
 add(geo,X+x,Y+y,Z+z,1,1,1,c,0,rx,rz)
}
function box(x,y,z,w,h,d,c,rz=0){
 add(block,X+x,Y+y,Z+z,w,h,d,c,0,0,rz)
}
function plinth(){
 // Polished red granite, with small inclusions on the exposed faces.
 put(plaque(2.56,.369,1.66,.015),0,.1815,0,'#885856')
 let state=53
 const rnd=()=>((state=Math.imul(state,1664525)+1013904223>>>0)/4294967296)
 for(let i=0;i<800;i++){
  const top=i>=360, x=X+(rnd()-.5)*2.495, y=Y+(top?.3668:.022+.314*rnd()), z=Z+(top?(rnd()-.5)*1.595:.8308)
  const a=.0025+rnd()*.006, b=a*(.42+.41*rnd()), color=['#a47b6c','#784949','#704949','#99675c'][i%4]
  if(top)tri([x-a,y,z],[x+a*.35,y,z+b],[x+a,y,z-b],color)
  else tri([x-a,y,z],[x+a,y-b,z],[x,y+b,z],color)
 }
 const rise=x=>.026*(1-cos(pi*x/.87))
 // The cast deck sweeps up at either end. Maintain the same curve along
 // its front and rear edges, including each of the three mouldings.
 for(const [w,h,d,y,b,c] of [[1.89,.034,1.10,.454,.009,black],[1.94,.085,1.13,.507,.015,bronze],[1.96,.032,1.15,.561,.008,patina]]){
  const deck=new T.BufferGeometry(),vertices=[],faces=[],a=h/2,f=d/2
  const section=[[-a,-f+b],[-a,f-b],[-a+b,f],[a-b,f],[a,f-b],[a,-f+b],[a-b,-f],[-a+b,-f]]
  for(let i=0;i<=24;i++){
   const x=(i/24-.5)*w
   for(const [dy,dz] of section)vertices.push(x,rise(x)+dy,dz*(1+.133*cos(pi*x/.88)))
   if(i<24)for(let k=0;k<8;k++){
    const m=i*8+k,n=i*8+(k+1)%8
    faces.push(m,m+8,n,n,m+8,n+8)
   }
  }
  for(let k=1;k<7;k++)faces.push(0,k,k+1,192,193+k,192+k)
  deck.setAttribute('position',new T.Float32BufferAttribute(vertices,3))
  deck.setIndex(faces)
  put(deck,0,y,0,c)
 }
 for(const s of [-1,1])for(const t of [-1,1]){
  for(const u of [.43,.85]){
   const foot=lathe([[0,0],[0,.044],[.011,.052],[.036,.051],[.049,.039],[.067+rise(u),.043],[.078+rise(u),.051],[.078+rise(u),0]])
   put(foot,s*u,.366,t*.39,black)
  }
  const x=s*.846,z=t*.41
  put(lathe([[0,0],[0,.058],[.02,.054],[.024,.042],[.083,.042],[.09,.05],[.104,.05],
    [.113,.037],[.3,.037],[.309,.047],[.322,.046],[.336,.04],[.364,.036],[.394,.05],
    [.423,.083],[.447,.093],[.464,.088],[.48,.065],[.489,.029],[.49,0]],20),x,.627,z,bronze)
  for(const h of [.097,.321])put(lathe([[h-.008,.045],[h-.004,.051],[h+.004,.051],[h+.008,.045]]),x,.627,z,patina)
 }
}
function pillar(){
 for(const [w,h,d,y,c] of [[.68,.04,.62,.597,black],[.64,.053,.574,.637,patina],[.59,.07,.53,.694,bronze],
   [.554,.046,.484,.75,patina],[.508,2.025,.428,1.778,bronze],[.53,.042,.458,2.774,patina]]){
  put(plaque(w,h,d,.012),0,y,-.042,c)
 }
 for(const s of [-1,1]){
  box(s*.222,1.769,.175,.012,1.96,.009,patina)
  box(s*.255,1.757,-.042,.009,1.945,.301,black)
  for(const t of [-1,1])box(s*.261,1.757,-.042+t*.155,.009,1.946,.012,patina)
 }
 // Cast inset frame, stepped border, raised Kai-style inscription.
 const mid=1.813
 for(const [w,h,z,c] of [[.376,.793,.179,black],[.354,.769,.191,patina],[.33,.74,.204,bronze],[.295,.707,.215,black]])
   put(plaque(w,h,.02,.004),0,mid,z,c)
 for(const s of [-1,1])for(const t of [-1,1]){
  const x=.141*s,y=mid+.345*t
  box(x-.022*s,y,.227,.062,.009,.009,edge)
  box(x,y-.025*t,.227,.009,.064,.009,edge)
  box(x-.029*s,y-.03*t,.228,.021,.021,.008,edge,pi/4)
 }
 Array.from('胜利舰').forEach((ch,i)=>add(glyph(ch),X,Y+mid+(1-i)*.202,Z+.231,.208,.212,.244,rubbed))
 // Anchor cast in low relief. Two opposing curved arms end in flukes.
 const anchorY=1.016
 put(new T.TorusGeometry(.026,.008,6,20),0,anchorY+.144,.197,edge)
 put(plaque(.024,.274,.021),0,anchorY-.01,.191,patina)
 put(plaque(.251,.021,.025),0,anchorY+.067,.196,edge)
 for(const s of [-1,1]){
  put(cord([[0,-.148],[s*.078,-.124],[s*.137,-.065]],.013,9),0,anchorY,.2,patina)
  put(relief(polygon([[s*.09,-.058],[s*.146,-.015],[s*.148,-.093]]),.021,.003),0,anchorY,.201,edge)
  add(stud,X+s*.122,Y+anchorY+.067,Z+.195,.017,.018,.016,patina)
 }
 put(cord([[0,.12,.199],[-.038,.036,.201],[.02,-.018,.209],[.052,-.072,.199],[.006,-.113,.205]],.006,16),0,anchorY,0,edge)
}
function wheel(){
 // The axis is tipped back. Local +Z points along the spindle, and each
 // handle is turned in the local XY plane before the whole wheel tilts.
 const tilt=-.567, height=2.971, forward=.212
 function onWheel(geo,x,y,z,c,a=0){
  const u=x*cos(a)-y*sin(a),v=x*sin(a)+y*cos(a)
  put(geo,u,height+v*cos(tilt)-z*sin(tilt),forward+v*sin(tilt)+z*cos(tilt),c,tilt,a)
 }
 const turned=(profile,n=56)=>lathe(profile,n).rotateX(pi/2)
 const lip=(radius,tube,z,c)=>onWheel(new T.TorusGeometry(radius,tube,6,64),0,0,z,c)
 onWheel(turned([[-.386,0],[-.386,.145],[-.187,.145],[-.156,.184],[-.113,.184],[-.101,.21],
  [-.085,.232],[.046,.237],[.059,.226],[.062,.193],[.077,.191],[.078,.162],[.086,.16],
  [.095,.14],[.099,0]]),0,0,0,bronze)
 lip(.225,.007,.057,patina)
 lip(.185,.008,.078,edge)
 lip(.143,.005,.094,patina)
 lip(.111,.004,.098,edge)
 // Compass rose in the raised central boss.
 const needle=relief(polygon([[0,.02],[-.012,.037],[0,.093],[.012,.037]]),.009,.002)
 for(let i=0;i<8;i++)onWheel(needle,0,0,.104,i%2?patina:edge,i*pi/4)
 onWheel(turned([[.096,0],[.096,.034],[.111,.031],[.122,.017],[.124,0]],20),0,0,0,edge)
 onWheel(turned([[-.044,.406],[-.04,.385],[.031,.385],[.045,.398],[.045,.51],[.038,.524],
  [-.034,.524],[-.045,.512],[-.044,.406]],80),0,0,0,bronze)
 lip(.399,.007,.045,patina)
 lip(.511,.006,.045,edge)
 lip(.522,.005,-.023,patina)
 // Turned spindle collars, pear-shaped handles, and raised radial shoes.
 const spoke=lathe([[.224,.042],[.25,.04],[.258,.032],[.275,.028],[.283,.035],[.292,.044],
   [.301,.045],[.317,.036],[.329,.025],[.35,.025],[.369,.034],[.39,.039]],14)
 const grip=lathe([[.506,.036],[.529,.039],[.539,.03],[.56,.028],[.574,.017],
  [.601,.018],[.652,.027],[.705,.04],[.742,.044],[.768,.043],[.789,.036],[.804,.024],[.811,.01],[.812,0]],16)
 const collar=lathe([[.542,.026],[.548,.035],[.555,.035],[.56,.026]],16)
 const shoe=plaque(.132,.156,.121,.011),frame=plaque(.111,.134,.015,.005), inset=plaque(.093,.115,.013,.004)
 const scroll=cord([[-.077,.45],[-.059,.47],[-.035,.469],[-.008,.446],[.03,.433],[.059,.443],[.052,.466],[.032,.464]],.007,16)
 const diamond=relief(polygon([[0,-.039],[.033,0],[0,.039],[-.033,0]]),.007,.002)
 for(let i=0;i<8;i++){
  const a=.135+i*pi/4
  onWheel(spoke,0,0,0,patina,a)
  onWheel(grip,0,0,0,bronze,a)
  onWheel(collar,0,0,0,edge,a)
  onWheel(shoe,0,.456,0,black,a)
  onWheel(frame,0,.456,.067,patina,a)
  onWheel(inset,0,.456,.079,bronze,a)
  onWheel(diamond,0,.456,.087,edge,a)
  onWheel(scroll,0,0,.05,patina,a+pi/8)
 }
}
export function helm(){
 group('helm')
 plinth()
 pillar()
 wheel()
}
