// Procedural, unoccupied model stage. Units are internal artwork coordinates.
import {group,box as b,cyl,ball,label,finish} from './mesh.js'
import d from './school-design.json' with {type:'json'}
const [clay,trim,roof,glass,sign]=({
  harbor:['#e3c8a1','#b55940','#304f60','#376074','#ffd775'],
  terra:['#c6744e','#ebd5ac','#673d31','#475361','#fff0ca'],
  jade:['#e1d9bf','#358476','#24525b','#3a6870','#fbce75']
})[d.palette]
let state=d.seed
const rand=()=>((state=(Math.imul(1664525,state)+1013904223)>>>0)/4294967296)
const white='#fff3df', dark='#35464a', sand='#ded3b8'
function house(o){
 const {x,z,w,h=4.4,d:depth,floors,id}=o
 const H=h*floors, front=z+depth/2, stone=id==='library'?trim:clay
 group(id)
 for(let j=0;j<floors;j++){
  // One mass per storey. The UE exporter turns it into wall panels and a floor.
  const y=.12+h*(j+.5)
  b(x,y,z,w,h,depth,stone)
  b(x,y+h/2-.11,z,w+.65,.29,depth+.64,j%2?white:trim)
  for(let axis of [0,1])for(let side of [-1,1]){
   const face=axis?w:depth, length=axis?depth:w, n=Math.max(3,Math.round(length/4.65)),step=(length-3)/n
   function panel(u,cy,offset,ww,hh,dd,c){
    const r=side*(face/2+offset)
    if(axis)b(x+r,cy,z+u,dd,hh,ww,c)
    else b(x+u,cy,z+r,ww,hh,dd,c)
   }
   for(let i=0;i<n;i++){
    const u=(i-(n-1)/2)*step
    if(!axis&&side===1&&Math.abs(u)<7.1)continue
    panel(u,y,.075,step*.76,2.5,.16,rand()<.13?'#78a4ab':glass)
    panel(u,y,.20,.096,2.56,.11,white)
    panel(u,y+.58,.21,step*.78,.10,.13,white)
    panel(u,y-1.31,.24,step*.83,.16,.42,white)
    if((i%3===0||id==='art')&&i>0)panel(u-step*.49,y,.28,.24,h-.35,.57,trim)
   }
   for(let p of [-1,1])panel((length/2-.7)*p,y,.23,1.23,h,.55,trim)
  }
  b(x,y,front+.19,13.3,h,.41,glass)
  for(let k=-3;k<=3;k++)b(x+2.1*k,y,front+.53,.19,h,.35,white)
  b(x,y+h/2-.17,front+.55,13.8,.32,.52,white)
 }
 b(x,H+.35,z,w+.9,.52,depth+.96,roof)
 for(let side of [-1,1]){
  b(x,H+.97,z+side*(depth/2-.3),w,.72,.36,white)
  b(x+side*(w/2-.2),H+.97,z,.41,.72,depth,white)
 }
 b(x-w*.27,H+1.35,z,8.5,1.67,5,clay)
 b(x-w*.27,H+2.24,z,8.9,.22,5.4,roof)
 for(let k=0;k<4;k++){
  const X=x+w*.12+3.3*k
  b(X,H+1.04,z,2.4,.8,2.5,'#bcc6c4')
  cyl(X,H+1.47,z,1,.15,dark,10)
 }
 for(let i of [-1,1]){
  b(x+i*7.6,H/2+.43,front+.55,1.6,H+.8,1.41,trim)
  for(let f=0;f<2;f++)cyl(x+i*(6+2.2*f),2.09,front+3.87,.37,4.18,white)
 }
 b(x,4.28,front+2.51,18.9,.52,5,roof)
 b(x,4.60,front+2.51,18.94,.15,5.07,sign)
 for(let i=0;i<3;i++)b(x,.19+i*.14,front+4.5-i*.49,19-.8*i,.16,3,sand)
 const text=id==='main'?d.name:o.label
 b(x,H+1.35,front+.56,Math.max(16,text.length*2.18+2),3.22,1,roof)
 label(text,x,H+1.35,front+1.13,1.89,2.15,sign)
 group('roads')
 b(x,.122,front+6.4,w+8,.055,12.6,sand)
}
function track(){
 group('stadium')
 const x=119,z=178
 b(x,.12,z,166,.1,260,'#61985a')
 function ring(r,y,c,t){
  for(let v of [-1,1]){
   b(x+v*r,y,z,t,.033,112,c)
   for(let i=0;i<48;i++){
    let a=Math.PI*(i+.5)/48*v
    b(x+Math.cos(a)*r,y,z+v*56+Math.sin(a)*r,t,.035,r*Math.PI/48+.055,c,-a)
   }
  }
 }
 ring(65,.21,'#bb5c45',14)
 for(let j=0;j<=6;j++)ring(58+j*2.33,.26,white,.125)
 for(let j=0;j<12;j++)b(x,.217,z-55+j*10,78,.075,10,j%2?'#43815a':'#509262')
 for(let s of [-1,1]){
  b(x+s*38,.28,z,.25,.05,118,white)
  b(x,.28,z+s*59,76,.05,.25,white)
  b(x,.28,z+s*40,40,.05,.25,white)
  for(let t of [-1,1]){
   b(x+t*20,.28,z+s*49.5,.25,.05,19,white)
   b(x+t*5,1.64,z+s*59,.21,2.82,.21,white)
  }
  b(x,3.06,z+s*59,10.3,.20,.21,white)
 }
 b(x,.28,z,76,.05,.25,white)
 for(let j=0;j<36;j++){let a=j*Math.PI/18;b(x+10*Math.cos(a),.3,z+10*Math.sin(a),.24,.05,1.81,white,-a)}
 group('courts')
 for(let j=0;j<4;j++){
  let X=62+j*37
  b(X,.13,366,33,.1,81,'#ae644a')
  b(X,.20,366,28,.08,66,'#457f91')
  b(X,.26,366,28,.04,.18,white)
  for(let s of [-1,1]){
   b(X+s*14,.26,366,.19,.04,66,white)
   b(X,.26,366+s*33,28,.04,.19,white)
   cyl(X,1.98,366+s*33,.16,3.82,dark)
   b(X,3.86,366+s*32,2.2,1.37,.16,white)
  }
 }
}
function entry(){
 group('gate')
 for(let s of [-1,1]){
  b(413+s*18,4.4,407,4,8.8,5,roof)
  for(let j=0;j<6;j++)b(413+s*18,.76+j*1.35,407,4.2,.18,5.24,trim)
  b(413+s*35,1.59,407,29,3.12,3.1,clay)
 }
 b(413,9,407,47,1.03,7.2,trim)
 b(413,9.7,407,48,.44,7.72,roof)
 b(413,9.21,410.67,31.5,3.2,.4,roof)
 label(d.name,413,9.25,410.98,2.05,2.34,sign)
 group('plaza')
 b(413,.106,346,122,.092,111,sand)
 for(let s of [-1,1])for(let j=0;j<8;j++){
  const x=413+s*22,z=293+j*13
  b(x,3.5,z,.83,7,.83,white)
  b(x,7.1,z,7,.39,13.01,roof)
  b(x,7.39,z,7.12,.19,13.01,trim)
  b(x,1.06,z,4.8,.37,1.8,clay)
 }
 for(let i=0;i<6;i++)b(413,.18,299+i*18,36,.045,.39,trim)
 group('garden')
 for(let x of [282,543])b(x,.14,344,110,.18,85,'#74a365')
}
function vegetation(){
 group('grove')
 for(let j=0;j<d.trees;j++){
  const side=j%2?1:-1
  let x=413+side*(71+rand()*105), z=310+rand()*70
  if(j%3===0){x=side===1?610:212;z=47+rand()*342}
  if(j%5===0){x=42+rand()*553;z=418+rand()*4}
  const H=5.3+rand()*5.81,t=2+rand()*1.7
  cyl(x,H*.29,z,.22,H*.58,'#694937',7)
  ball(x,H*.77,z,t,H*.36,t,['#4c7642','#89a153','#30766a','#799144'][j%4])
 }
}
export function campus(){
 group('base')
 b(327.5,-4.8,232,619,2.25,402,'#243f4a')
 b(327.5,-3.54,232,619.25,.31,402.25,'#d6a660')
 b(327.5,-1.66,232,619,3.48,402,'#c1b79d')
 group('roads')
 b(213,.09,215,16,.036,349,'#6e7470')
 b(422,.09,284,394,.036,10,'#88847a')
 for(let j=0;j<51;j++)b(213,.124,45+j*6.5,.24,.03,3.6,white)
 track()
 for(let o of d.buildings)house(o)
 entry()
 vegetation()
 return finish()
}
