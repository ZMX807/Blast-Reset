import {box as b,ball as o,cyl as c,tri,group as g,rand as r,label} from './mesh.js'
const green=['#478153','#64933e','#81a24b','#386843','#728d49','#689654','#497842'],maroon='#82453b',tile='#e8d9c8',gilt='#ffcf57',road='#758083',glass='#244355',white='#fff7e7',granite='#d9b8a7'
const gray='#435258',pick=a=>a[Math.floor(a.length*r())],TAU=Math.PI*2
const sin=Math.sin,cos=Math.cos,lerp=(x,y,t)=>x+(y-x)*t
const verdant=[
 ['#285139','#356f45','#4b8352','#6e9d4c','#94b65e'],
 ['#335b38','#4d7337','#628a3f','#77a84e','#a6c76b'],
 ['#2b5246','#326c50','#407954','#61955b','#86a761'],
 ['#445a32','#547439','#739541','#87a854','#b2be64'],
 ['#2e5637','#427341','#558746','#75a34b','#acd06a']]
const blossoms=['#533e3c','#965062','#cc7783','#efa6a7','#f7c5b7']
const stem='#685041',limestone='#cbb29e',iron='#313c44',steel='#bfc5bd',rubber='#29323a'
function quad(a,d,e,f,col){tri(a,d,e,col);tri(a,e,f,col)}
function strip(x,z,w,d,col,y=.02,h=.09){b(x,y-h*.5,z,w,h,d,col)}
function paint(x,z,w,d,col,y){
 quad([x-w/2,y,z-d/2],[x-w/2,y,z+d/2],[x+w/2,y,z+d/2],[x+w/2,y,z-d/2],col)
}
function beam(a,d,w,col,h=w){
 let dx=d[0]-a[0],dy=d[1]-a[1],dz=d[2]-a[2]
 b((d[0]+a[0])/2,(d[1]+a[1])/2,(d[2]+a[2])/2,Math.hypot(dx,dy,dz),h,w,col,-Math.atan2(dz,dx),0,Math.atan2(dy,Math.hypot(dx,dz)))
}
function tree(x,z,h=6,pop=false){
 // Staggered canopy clusters sit above three independent forks. The lower trunk is whitewashed.
 const focal=x>350&&x<489&&z>283&&z<403 || x>236&&x<266&&z>179&&z<249
 const flowers=!pop&&focal&&r()<.23
 let tint=flowers?blossoms:pick(verdant),a=r()*TAU,w=h*(pop?.22:.38)*(.84+r()*.29),t=Math.max(.086,h*(pop?.018:.025))
 const base=pop?.36:.28
 c(x,.66,z,t+.014,1.32,'#d7cdb5',5)
 c(x,h*.30+.65,z,t,h*.60-1.30,stem,5)
 for(let j=0;j<3;j++){
  const phi=a+j*2.091+r()*.34,U=cos(phi)*w,V=sin(phi)*w,y=h*(base+.18+.066*r())
  if(j<2||focal)beam([x,h*(base-.08+j*.042),z],[x+U*.63,y,z+V*.63],t*.79,stem)
  o(x+U*.53,y+.055*h,z+V*.53,w*(.57+r()*.13),h*(pop?.246:.19),w*(.57+r()*.14),tint[1+j%2])
  o(x-U*.40,(.68+r()*.046)*h,z-V*.40,w*.69,h*(pop?.204:.19),w*(.63+r()*.1),tint[2+j%2])
 }
 o(x+.12*w*cos(a),h*.84,z+.10*w*sin(a),w*.7,h*(pop?.21:.18),w*.68,tint[3])
 if(focal){
  for(let j=0;j<13;j++){
   let phi=j*2.4+a,fac=.38+.52*r(),dx=cos(phi)*w*fac,dz=sin(phi)*w*fac,dy=h*(.93-.25*fac-.16*r())
   if(j%3===0)beam([x,h*.46,z],[x+dx*.92,dy,z+dz*.92],t*.45,stem)
   o(x+dx,dy,z+dz,w*.35,h*(pop?.163:.135),w*.37,tint[j%3+2])
  }
 }
}
function row(x,z,u,v,step,h,pop=true){
 let n=Math.max(1,Math.ceil(Math.hypot(u-x,v-z)/step))
 for(let i=0;i<=n;i++)tree(lerp(x,u,i/n)+r()*.53-.25,lerp(z,v,i/n)+r()*.53-.25,h*(.84+r()*.29),pop)
}
function bed(x,z,w,d,y=.37){
 strip(x,z,w,d,'#d5c6b0',y,.23);strip(x,z,w-.49,d-.49,'#87a458',y+.11,.12)
}
function garden(x,z,w,d){
 bed(x,z,w,d)
 for(let j=0;j<Math.ceil(w*d/35);j++){
 let u=x+(r()-.5)*(w-3),v=z+(r()-.5)*(d-3)
 if(j%5===0)tree(u,v,3+r()*4)
 else {
  let k=.64+.65*r(),col=pick(['#68833b','#88a84a','#9b3940','#6d9639','#477745','#40663e'])
  o(u,.86,v,1.55*k,1.16*k,1.46*k,col)
  if(j%3===0)o(u+.69,1.21,v+.5,1.02*k,.76*k,1.05*k,col==='#9b3940'?'#d67971':'#92ac54')
 }
 }
}
function pine(x,z,height){
 c(x,height*.30,z,.19,height*.6,stem,7)
 for(let i=0;i<5;i++){
  const a=i*2.4,R=height*(.45-.061*i),y=height*(.31+.14*i)
  let dx=.23*R*cos(a),dz=.23*R*sin(a)
  beam([x,y-.62,z],[x+dx*2.7,y+.15,z+dz*2.7],.11,stem)
  for(let j=0;j<4;j++)o(x+dx+.36*R*cos(a+1.57*j),y+.08*j,z+dz+.36*R*sin(a+1.57*j),R*.65,.62,R*.67,verdant[2][1+(i+j)%3])
 }
}

// DeepSeek Harness contribution, two mirrored cubic arms
function lamp(x,z){
 const iron='#26393c',bronze='#ae8049',milk='#fff7cf'
 b(x,.18,z,.58,.36,.58,gray);c(x,.5,z,.19,.75,iron,8);c(x,1.97,z,.094,3.04,iron,8)
 for(let y of [.85,2.85,3.43])c(x,y,z,.143,.112,bronze,8)
 c(x,3.485,z,.205,.074,iron,10);o(x,3.82,z,.38,.38,.38,milk,true)
 let P=[[.04,2.88],[.34,2.88],[.74,2.96],[.74,3.2]]
 function B(t,k){let u=1-t;return u*u*u*P[0][k]+3*u*u*t*P[1][k]+3*u*t*t*P[2][k]+t*t*t*P[3][k]}
 for(let s of [-1,1]){
  let p=P[0];for(let i=1;i<=8;i++){let q=[B(i/8,0),B(i/8,1)],dx=s*(q[0]-p[0]),dy=q[1]-p[1]
  b(x+s*(p[0]+q[0])/2,(p[1]+q[1])/2,z,Math.hypot(dx,dy)+.03,.085,.09,iron,0,0,Math.atan2(dy,dx));p=q}
  c(x+s*.74,3.21,z,.105,.095,bronze,8);c(x+s*.74,3.26,z,.169,.069,iron,9)
  o(x+s*.74,3.5,z,.29,.29,.29,milk,true)
 }
}

function vehicle(x,z,bus=false,index=0){
 const col=bus?['#dfab52','#e7bd6b','#eee7d9'][index]:pick(['#f8f6ea','#d8ddd8','#495057','#567287','#817a76','#aebabc','#b4443b','#f2f0e2'])
 let w=bus?2.54:1.88,d=bus?11.2:4.5,h=bus?3.14:1.53
 const rad=bus?.512:.34,base=bus?.026:.165
 const C=(X,Y,Z,W,H,D,color,ry,rx,rz)=>b(x+X,base+Y,z+Z,W,H,D,color,ry,rx,rz)
 C(0,rad,0,w*.76,.38,d*.84,iron)
 C(0,h*.424,0,w,h*.36,d,col)
 if(bus){
  C(0,2.4,0,w*.978,1.3,d-.042,glass)
  C(0,3.10,0,w,.23,d,col)
  C(0,3.244,-.7,1.36,.25,4.76,'#eae6d9')
  for(let i=0;i<5;i++){
   c(x,3.44,z+i*.86-2.37,.357,.11,gray,11)
   c(x,3.516,z+i*.86-2.37,.228,.088,'#aaa994',10)
  }
  for(let s of [-1,1]){
   C(s*w*.5,1.53,0,.068,.13,d,iron)
   C(s*w*.501,1.21,.17,.078,.115,d-.61,white)
   for(let j=0;j<=6;j++)C(s*w*.495,2.48,1.48*j-4.9,.096,1.06,.107,'#374852')
   C(s*w*.51,2.22,5.41,.7,.095,.075,gray)
   C(s*w*.614,2.06,5.52,.118,.41,.19,iron)
   C(s*w*.456,2.3,d/2, .138,1.37,.08,'#383d3a')
   C(s*w*.44,2.21,-d/2,.17,1.39,.11,col)
   C(s*w*.41,1.23,-d/2,.28,.42,.09,'#b52e25')
   C(s*w*.427,1.04,d/2+.065,.12,.19,.085,'#f3aa32')
   C(s*w*.29,1.03,d/2+.06,.454,.19,.095,white)
  }
  C(0,2.19,5.615,2.185,1.49,.11,'#254252')
  C(0,2.826,5.685,1.65,.252,.051,'#263033')
  C(0,.68,5.59,2.5,.25,.19,gray)
  C(0,1.09,5.66,1.09,.46,.115,iron)
  C(0,.73,5.712,.52,.163,.085,'#d7a344')
  C(0,1.078,5.758,1.145,.052,.045,white)
  C(0,1.86,5.73,.062,.77,.033,gray)
  for(let j=0;j<2;j++)C(1.30,1.87,3.41+j*.547,.071,2.06,.484,'#1c3742')
 }else{
  C(0,.997,-.12,w*.929,.62,d*.507,glass)
  C(0,1.365,-.12,w*.896,.19,d*.492,col)
  for(let s of [-1,1]){
   C(0,.99,s*1.364-.12,w*.905,.769,.14,glass,0,-s*.75)
   C(.53*s,.684,d*.505,.424,.163,.136,white)
   C(.59*s,.72,-d*.504,.377,.18,.091,'#d1523f')
   C(s*w*.472,1.064,.023,.067,.5,.133,col)
   C(s*w*.53,1.02,.851,.225,.113,.156,col)
  }
  C(0,.512,d*.507,.79,.279,.089,iron)
  C(0,.523,d*.521,.394,.12,.069,'#3f698f')
 }
 for(let s of [-1,1])for(let j of [-1,1]){
  const X=x+s*(w*.5-.056),Z=z+j*d*(bus?.291:.329)
  c(X,base+rad,Z,rad,bus?.308:.181,rubber,bus?14:7,Math.PI/2)
  c(X+s*(bus?.172:.106),base+rad,Z,rad*.581,.066,steel,bus?12:6,Math.PI/2)
  if(bus)c(X+s*.213,base+rad,Z,.177,.045,gray,8,Math.PI/2)
 }
}
function scrollWall(){
 // Continuous swept granite scroll with a rolled lip at both ends.
 const center=t=>[380+21.48*t,382.1-1.98*sin(TAU*t)]
 function side(t,k,y=0){
  const [x,z]=center(t),ang=Math.atan2(-1.98*TAU*cos(TAU*t),21.48)
  return [x-k*.61*sin(ang),y,z+k*.61*cos(ang)]
 }
 const top=t=>6.075+2.17*cos(Math.PI*t)+.64*sin(TAU*t)
 const shades=['#703732','#733933','#7b3b34','#753b33']
 for(let j=0;j<60;j++){
  const t=j/60,q=(j+1)/60,H=top(t),J=top(q)
  for(let s of [-1,1]){
   let a=side(t,s),d=side(q,s),e=side(q,s,J),f=side(t,s,H)
   quad(a,d,e,f,shades[Math.floor(j/3)%4]);quad(f,e,side(q,s,J+.14),side(t,s,H+.14),'#a86553')
  }
  quad(side(t,-1,H+.14),side(t,1,H+.14),side(q,1,J+.14),side(q,-1,J+.14),'#bd806f')
 }
 for(let t of [0,1]){
  let [x,z]=center(t),h=top(t),s=t?1:-1
  c(x,h*.5,z,1.07,h+.08,'#723831',24)
  c(x,h+.118,z,1.095,.157,'#a96253',24)
  for(let k=0;k<36;k++){
   let point=(i,off)=>[x+(1.009-.021*i+off)*s*cos(i*.272),h+.192+i*.018,z+(1.009-.021*i+off)*sin(i*.272)]
   let lo=i=>[point(i,0)[0],h+.166,point(i,0)[2]]
   quad(lo(k),lo(k+1),point(k+1,0),point(k,0),'#79413b')
   quad(point(k,0),point(k+1,0),point(k+1,-.114),point(k,-.114),'#c99682')
  }
  for(let j=1;j<5;j++)c(x,h*j/5,z,1.081,.061,'#5d302a',24)
 }
 for(let j=0;j<20;j++){
  let t=(j+.5)/20
  for(let k of [-1,1])beam(side(t,k,.18),side(t,k,top(t)),.03,'#60352e')
 }
}

function slidingGate(x1,x2,z=382){
 const n=Math.floor((x2-x1)/.54),step=(x2-x1)/n
 for(let y of [.23,1.44])b((x1+x2)*.5,y,z,x2-x1,.092,.146,steel)
 for(let i=0;i<n;i++){
  const x=x1+i*step
  b(x,.82,z,.082,1.42,.208,steel)
  b(x,1.565,z,.11,.08,.23,white)
  for(let s of [-1,1])beam([x,.36,z+.039*s],[x+step,1.284,z+.039*s],.054,'#8e9ba2')
  if(!(i%3))c(x,.124,z,.123,.23,rubber,8,0,Math.PI*.5)
 }
 b(x2,.86,z,.47,1.67,.33,gray)
 b(x2,1.13,z+.175,.399,.56,.056,iron)
 for(let i=-1;i<2;i++)b(x2,1.12+.135*i,z+.215,.25,.053,.04,'#ffb13b')
}
function guardhouse(){
 const burg='#783c30',slate='#6c797c'
 b(461.5,1.726,381.5,18,3.452,7.8,burg)
 b(461.5,.34,381.5,18.16,.68,7.96,'#563535')
 for(let j=-2;j<=2;j++){
  const x=461.5+j*3.48
  for(let side of [-1,1]){
   const z=381.5+side*3.936,W=2.85,door=j===-2
   b(x,door?1.54:2.24,z,W,door?3.08:1.75,.194,glass)
   b(x,2.88,z+side*.099,W-.14,.39,.033,'#648799')
   for(let k of [-1,0,1])b(x+k*1.398,door?1.57:2.24,z+side*.122,.098,door?3.14:1.84,.104,steel)
   for(let y of [2.67,3.124])b(x,y,z+side*.139,W,.082,.081,steel)
   if(!door)b(x,1.346,z+side*.129,W+.16,.135,.34,limestone)
   else for(let s of [-1,1])b(x+s*.18,1.42,z+side*.181,.046,.68,.054,gilt)
  }
 }
 for(let x of [452.46,470.54])for(let z of [379.74,383.23]){
  b(x,2.2,z,.138,1.79,2.83,glass)
  for(let u of [-1.4,0,1.4])b(x,2.2,z+u,.23,1.87,.095,steel)
  for(let h of [1.32,2.74,3.10])b(x,h,z,.249,.114,2.85,steel)
 }
 const cornice=(x,s,y)=>[x,y??4.54-.706*((x-460)/11.85)**2-.47*(x-460)/11.85,381.5+s*3.9]
 for(let s of [-1,1]){
  for(let i=0;i<18;i++){
   let x=452.5+i
   quad(cornice(x,s,3.452),cornice(x+1,s,3.452),cornice(x+1,s),cornice(x,s),'#774136')
  }
  let x=461.5+s*9
  quad(cornice(x,-1,3.452),cornice(x,1,3.452),cornice(x,1),cornice(x,-1),'#714139')
 }
 b(461.5,3.418,381.5,18.181,.107,7.93,'#9b6150')
 const edge=(t,s,y)=>[460+11.85*t,4.52-.706*t*t-.47*t+y,381.5+s*(5.68-.71*t)]
 for(let j=-18;j<18;j++){
  let t=j/18,q=(j+1)/18
  for(let y of [0,.404])quad(edge(t,-1,y),edge(t,1,y),edge(q,1,y),edge(q,-1,y),y?'#e1ddc2':'#ada38f')
  for(let s of [-1,1]){
   quad(edge(t,s,0),edge(t,s,.404),edge(q,s,.404),edge(q,s,0),white)
   beam(edge(t,s,.11),edge(q,s,.11),.063,slate)
  }
  if(j%4===0)beam(edge(t,-1,.42),edge(t,1,.42),.058,steel)
 }
 for(let s of [-1,1])quad(edge(s,-1,0),edge(s,1,0),edge(s,1,.404),edge(s,-1,.404),white)
 // Four tapered bronze fins converge above the roof.
 for(let k=0;k<4;k++){
  const a=k*Math.PI*.5+.42,dx=cos(a),dz=sin(a)
  let p=(j,s,t)=>[456+dx*(2.43-j*2.22+t)-dz*s,4.39+10.69*j,381+dz*(2.43-j*2.22+t)+dx*s]
  beam([456+3.463*dx,.012,381+3.463*dz],[456+2.42*dx,4.63,381+2.42*dz],.933,maroon,.967)
  for(let s of [-1,1]){
   quad(p(0,.64,s*.16),p(0,-.64,s*.16),p(1,-.169,s*.08),p(1,.169,s*.08),s>0?'#693e36':'#774b3d')
   quad(p(0,s*.64,.16),p(0,s*.64,-.16),p(1,s*.169,-.08),p(1,s*.169,.08),'#a47750')
  }
 }
 // Polycarbonate roof, arches and eave gutters.
 const arch=(i,z)=>[453.4+i*.467,3.57-.0137*i*i,z]
 for(let i=-8;i<8;i++){
  for(let j=0;j<8;j++){
   let z=384.61+j*1.16
   quad(arch(i,z),arch(i+1,z),arch(i+1,z+1.16),arch(i,z+1.16),j%2?'#537996':'#587f9f')
  }
  for(let j=0;j<=4;j++)beam(arch(i,384.61+2.32*j),arch(i+1,384.61+2.32*j),.072,steel)
  if(i%2===0)beam(arch(i,384.61),arch(i,393.89),.056,slate)
 }
 for(let s of [-1,1]){
  const x=453.4+s*3.65
  b(x,2.718,389.25,.182,.21,9.42,steel)
  for(let z of [386.93,389.25,393.78]){
   c(x,1.35,z,.084,2.7,slate,8)
   beam([x,2.08,z],[x-.86*s,2.935,z],.085,steel)
  }
 }
 for(let x of [450.1,452.31,454.52,456.73]){
  b(x,.92,389.61,.062,.063,7.1,steel)
  for(let z of [386.11,389.61,393.11])c(x,.452,z,.053,.91,slate,7)
 }
}
function gate(){
 g('gate')
 scrollWall();guardhouse()
 b(424,1.45,382.75,19,2.82,1.47,granite)
 b(424,.117,382.75,19.82,.234,2.07,'#593e3a')
 b(424,.339,382.75,19.46,.22,1.81,maroon)
 b(424,.479,382.75,19.25,.095,1.68,'#b67e68')
 b(424,2.882,382.75,19.12,.084,1.57,'#ead2bd')
 b(424,2.947,382.75,18.99,.062,1.439,'#d7ad99')
 for(let s of [-1,1])b(424+9.41*s,1.67,383.503,.065,2.22,.046,'#ab7662')
 label('东营市胜利第一中学',424,1.586,383.529,1.68,1.95,'#dc8723')
 for(let i=0;i<6;i++){
  let x=416.15+i*3.14
  b(x,.174,384.19,.407,.22,.33,gray,0,.32);b(x,.288,384.256,.367,.054,.21,'#fff0b0',0,.32)
 }
 slidingGate(402.475,414.12);slidingGate(433.716,442.42)
 for(let k=0;k<2;k++){
  let x=443.06+k*4.722
  b(x,.849,382,.493,1.7,.475,maroon)
  b(x,1.415,382.276,.403,.36,.15,iron)
  for(let i=0;i<9;i++)b(x-.27+i*.555,1.04,382,.549,.162,.105,i%2?white:'#c33f2a')
 }
 for(let i=0;i<3;i++)vehicle(393.8+6.84*i,390,true,i)
 for(let i=0;i<=28;i++){
  let x=400+i*2.27
  if(x>404&&x<414||x>433&&x<444)continue
  c(x,.362,402.12,.101,.736,steel,9)
  c(x,.607,402.12,.112,.127,i%2?gilt:'#c14534',9)
  o(x,.735,402.12,.113,.085,.113,steel)
 }
 for(let x of [412.95,415.32,432.68,435.05])for(let z of [385,389]){
  b(x,.045,z,.48,.09,.48,rubber)
  for(let j=0;j<3;j++)c(x,.213+j*.204,z,.194-.046*j,.209,j===1?white:'#e3542c',8)
 }
}

function mast(){
 for(let i=0;i<4;i++)b(424,.345+i*.242,352,10-i*.524,.248,5.67-i*.324,i===3?'#8f3732':granite)
 b(424,1.255,352,8.52,.118,4.78,'#b84536')
 for(let j=0;j<3;j++)c(424,1.415+.206*j,352,.493-j*.114,.215,steel,16)
 c(424,10.77,352,.11,18.19,'#ccc9bb',16)
 c(424,19.82,352,.137,.16,'#a47943',12)
 o(424,19.993,352,.185,.185,.185,gilt,true)
 for(let s of [-1,1]){
  const x=424+s*3.94
  for(let y of [1.525,2.14])b(x,y,352,.143,.123,4.54,white)
  for(let j=-4;j<=4;j++){
   let z=352+j*.547
   b(x,1.718,z,.114,.835,.114,tile)
   if(!(j%4)){
    b(x,1.765,z,.227,1.012,.227,white)
    b(x,2.285,z,.29,.097,.29,tile)
    o(x,2.426,z,.128,.148,.128,white)
   }else o(x,1.835,z,.117,.19,.117,white)
  }
 }

}
function column(x,z){
 b(x,.328,z,1.536,.351,1.536,limestone)
 b(x,.643,z,1.188,.315,1.188,granite)
 c(x,3.8,z,.392,6.12,'#e1c0ae',16)
 for(let j=0;j<2;j++){
  let y=j?6.72:.96
  c(x,y,z,.534,.303,j?granite:limestone,16)
  c(x,y+.21,z,.596,.132,tile,16)
  c(x,y-.182,z,.489,.119,tile,16)
 }
 c(x,7.086,z,.48,.167,granite,16)
 // Alternating bands of carved stone.
 for(let k=0;k<8;k++){
  const q=(j,h,R)=>[x+R*cos(j*Math.PI/6+k*.37),1.32+k*.637+.13*sin(j*Math.PI/3)+h,z+R*sin(j*Math.PI/6+k*.37)]
  for(let j=0;j<12;j++){
   quad(q(j,0,.39),q(j,.168,.455),q(j+1,.168,.455),q(j+1,0,.39),'#c69783')
   quad(q(j,.168,.455),q(j,.241,.39),q(j+1,.241,.39),q(j+1,.168,.455),tile)
  }
 }
}
function plaza(){
 g('plaza')
 strip(424,325,95,84,tile,.16,.395)
 for(let i=-4;i<=4;i++){
  const x=424+i*10.1,z=325+i*9.5
  paint(x,325,.67,76.66,'#b8a190',.214)
  for(let j=-4;j<4;j++){
   let u=424+(j+.5)*10.1
   paint(u,z,8.796,.66,'#b8a190',.214)
   for(let s of [-1,1])paint(u+s*4.6125,z,.205,.66,'#b8a190',.214)
  }
  for(let s of [-1,1]){
   paint(x+.596*s,325,.112,76.66,'#b99f90',.214)
   for(let j=-4;j<4;j++)paint(424+(j+.5)*10.1,z+s*.598,8.794,.112,'#b99f90',.214)
  }
  for(let j=-4;j<=4;j++)paint(x,325+j*9.5,.51,.51,'#906d5d',.272)
 }
 for(let s of [-1,1]){
  for(let j=0;j<6;j++)column(424+s*43,289+j*13.7)
  for(let i=0;i<4;i++)lamp(424+s*46.93,290+i*23)
 }
 mast()
 for(let i=0;i<2;i++)o(424,.29+i*.255,363,7.52-i*.31,.91,2.82-i*.31,i?'#67954a':limestone,true)
 for(let j=0;j<26;j++){
  let t=j*2.39996,x=424+6.46*cos(t),z=363+2.01*sin(t)
  o(x,.773+r()*.265,z,1.22,.78,.825,pick(verdant[1].slice(1)))
 }
 for(let j=0;j<15;j++){
  let x=419.2+9.6*r(),z=362.29+1.52*r(),h=.83+(1-Math.abs(x-424)/7)*1.24*r()
  o(x,1.014,z,.89+r(),h,.771+r()*.486,pick(['#897965','#bdab97','#92877c','#cdbb9e']))
 }
}

function frontFence(x0,x1,z){
 const bays=Math.round((x1-x0)/5.5),spacing=(x1-x0)/bays
 for(let j=0;j<=bays;j++){
  const x=x0+j*spacing
  b(x,1.072,z,.581,2.15,.608,'#955f50')
  b(x,2.194,z,.69,.14,.735,limestone)
  b(x,2.317,z,.591,.11,.62,tile)
  if(j===bays)break
  const u=x+spacing*.5
  b(u,.193,z,spacing-.555,.386,.473,'#ae796a')
  b(u,.428,z,spacing-.535,.105,.548,limestone)
  for(let y of [.647,1.68,1.885])b(u,y,z,spacing-.55,.081,.099,iron)
  for(let k=1;k<15;k++){
   let v=x+.16+k*(spacing-.32)/15
   b(v,1.213,z,.059,1.54,.069,iron)
   if(!(k%3))b(v,2.024,z,.092,.121,.092,'#9b7955',0,0,.785)
  }
 }
}
function avenue(){
 frontFence(43,378.94,381.51);frontFence(471.11,608,381.51)
 const amber='#f1c155',chalk='#f4eddc'
 strip(328,417,617,27,'#656f76',.085,.192)
 for(let z of [416.5,417.5])for(let [x,w] of [[206.25,373.5],[428,46],[551.75,169.5]])paint(x,z,w,.18,amber,.172)
 for(let z of [405,409,413,421,425,429])for(let j=0;j<74;j++){
  let x=24+j*8.3
  if(x>390&&x<405||x>452&&x<466||[382.4,411.6,444.4,473.6].some(v=>Math.abs(x-v)<6.7))continue
  paint(x,z,4.66,.19,chalk,.172)
 }
 for(let x of [397,459]){
  for(let i=0;i<24;i++)paint(x,405+i*1.06,6,.545,chalk,.172)
  for(let s of [-1,1]){
   paint(x+s*4.11,417+s*6.9,.314,11.44,chalk,.172)
   for(let j=0;j<3;j++){
    const u=x+s*14.6,z=417+s*(2.32+j*4.04)
    paint(u,z,4.72,.259,chalk,.176)
    tri([u-4.31*s,.176,z],[u-2.36*s,.176,z-.75],[u-2.36*s,.176,z+.75],chalk)
   }
  }
 }
 for(let x of [378,471])for(let i=0;i<10;i++)paint(x,367.48+i*1.12,4,.58,tile,.146)
 for(let x of [29,622])for(let j=0;j<42;j++)paint(x,48+j*8.3,.19,4.8,white,.074)
 for(let z of [403.27,430.74])for(let [x,w] of z<410?[[207.55,371],[545.66,164.99]]:[[325,608]]){
  strip(x,z,w,.54,'#cac1ac',.208,.26)
 }
 // Painted bus slots and the two yellow hatched buffer areas outside the entry.
 for(let i=0;i<4;i++)paint(390.38+6.84*i,391.66,.147,12.919,chalk,.069)
 for(let x of [421.555,426.445]){
  for(let z of [388,398])paint(x,z,4.761,.13,amber,.068)
  for(let s of [-1,1])paint(x+s*2.319,393,.13,9.87,amber,.068)
  for(let j=0;j<4;j++){
   let z=388.33+j*1.86
   quad([x-2.254,.068,z],[x-2.254,.068,z+.17],[x+2.254,.068,z+3.683],[x+2.254,.068,z+3.513],amber)
  }
 }
}
function exhibit(x,z,s,i){
 // Powder-coated frames, recessed panels and projecting caps on the plaza edge.
 const ruby='#983128',bronze='#a76c47'
 for(let k of [-1,1]){
  b(x,1.527,z+k*2.878,.262,3,.227,ruby)
  b(x,.381,z+k*2.878,.431,.56,.403,limestone)
  b(x,3.126,z+k*2.878,.306,.19,.334,bronze)
 }
 b(x,1.917,z,.156,1.936,5.73,ruby)
 b(x,2.911,z,.62,.094,6.404,bronze)
 b(x,3.024,z,.43,.156,6.155,ruby)
 b(x+s*.092,1.857,z,.06,1.591,5.4,'#e9d7bb')
 for(let j=0;j<3;j++){
  let v=z+(j-1)*1.736
  b(x+s*.137,2.405,v,.059,.19,1.619,i%3?'#ac4631':'#416672')
  b(x+s*.137,2.028,v-.381,.058,.448,.777,['#ba6356','#698788','#dfa053'][(i+j)%3])
  for(let k=0;k<4;k++)b(x+s*.156,2.191-k*.11,v+.435,.043,.039,.652,gray)
  for(let k=0;k<4;k++)b(x+s*.156,1.661-k*.117,v,.048,.045,1.527-k*.081,'#856959')
 }
}
function bench(x,z,side){
 for(let k of [-1,1]){
  b(x,.319,z+k*.911,.491,.634,.121,iron)
  b(x-.232*side,.811,z+k*.911,.085,.777,.094,iron,0,0,side*.084)
 }
 for(let k=-1;k<=1;k++){
  b(x+k*.162,.653,z,.145,.096,2.249,'#ac6540')
  b(x-(.256+.021*k)*side,.98+.143*k,z,.071,.123,2.248,'#944628')
 }
}
function promenade(){
 for(let s of [-1,1]){
  let x=s===1?473.83:375.19
  for(let i=0;i<8;i++){
   let z=i<4?292.5+i*8:335+(i-4)*8
   exhibit(x,z,-s,i)
   if(i%2===0)bench(x-s*2.22,z+.155,-s)
  }
  for(let z of [305,348]){
   let X=s===1?479:370
   bed(X,z,11,34)
   row(X-2,z-15,X-2,z+15,4.7,8.5);row(X+2,z-15,X+2,z+15,4.7,8.5)
   for(let v of [-1,1])for(let j=0;j<34;j++){
    const u=X+v*(4.56+.29*r()),k=z+j-16.5
    o(u,.819,k,.818,.663+r()*.277,.866,pick(verdant[1].slice(1,4)))
   }
  }
 }
 for(let x of [346,503]){
  c(x,.39,329,3.85,.42,limestone,32)
  c(x,.608,329,3.43,.22,'#567944',32)
  pine(x,329,6.85)
  for(let i=0;i<27;i++){
   let a=i*TAU/27,u=x+2.87*cos(a),v=329+2.87*sin(a)
   o(u,.858,v,.719,.357,.716,pick(verdant[1]))
   for(let j=0;j<4;j++)o(u+.79*r()-.39,1.143+.106*r(),v+.79*r()-.39,.197,.167,.197,pick(['#e54d39','#ff8b67','#ffb240']))
  }
 }
}
function shelter(){
 // Three tension anchors and a doubly curved membrane with radial seams.
 const A=[243,18,176],B=[259,10,220],C=[243,16,243]
 for(let p of [A,B,C]){
  let [x,y,z]=p
  c(x,y*.5,z,.21,y,white,12)
  c(x,.644,z,.432,.87,steel,12)
  c(x,y,z,.272,.236,iron,12)
  let q=[x+(p===B?3.5:-2.65),.313,z+(p===B?0:p===A?-3:3)]
  beam(p,q,.091,steel);b(...q,1.06,.55,1.04,limestone)
 }
 const membrane=(i,j)=>{
  let t=i/24,f=j/12,a=1-f,h=18-2*t-4.3*sin(t*Math.PI),k=sin(f*Math.PI)
  return [a*(243+4*sin(Math.PI*t))+259*f-1.6*k,a*h+10*f-2.7*k+.139*sin(i*Math.PI/2)*a*k,(176+67*t)*a+220*f+2.83*k*(1-2*t)]
 }
 for(let i=0;i<24;i++){
  const shade=i%4<2?'#248eba':'#289cc8'
  for(let j=0;j<12;j++){
   const p=membrane(i,j),q=membrane(i+1,j),v=membrane(i,j+1)
   if(j===11)tri(p,q,B,shade)
   else quad(p,q,membrane(i+1,j+1),v,shade)
   if(j===0)beam(p,q,.133,steel)
   if(i%4===0)beam(p,v,.094,white)
   if(i===23)beam(q,membrane(i+1,j+1),.093,white)
  }
 }
 for(let x of [247,256])for(let z of [199,209,219,229])bench(x,z,x<250?1:-1)
 for(let z of [187,197,213,232])for(let x of [281,295])tree(x+r()*4,z,6,false)
}

export function land(){
 g('base')
 b(327.5,-4.88,232,619,2.25,402,'#234551');b(327.5,-3.61,232,619.25,.31,402.25,'#e0ab67')
 b(327.5,-1.90,232,619,3.12,402,'#dfcbaa')
 strip(327.5,232,618,401,road,-.004,.429)
 g('roads');avenue()
 g('garden')
 for(let a of [[324,42,573,14],[39,216,11,329],[613,215,11,330],[209,391,336,18],[549,391,142,18]])bed(...a)
 for(let [x,z,w,d] of [[300,329,122,82],[551,327,115,90],[576,203,74,114],[423,206,200,129],[274,209,61,62]])strip(x,z,w,d,'#e3d2b9',.23)
 strip(425,274.25,22,7.5,'#e3d2b9',.23);for(let x of [346,503])c(x,.224,328,18.92,.19,tile,48)
 for(let j=-3;j<=3;j++)for(let s of [-1,1])paint(570+j*9.5,196+s*34,.21,32,'#a68f7b',.31)
 for(let z=150;z<250;z+=10.5){
  if(z>178&&z<214)continue
  for(let i=-3;i<3;i++)paint(570+(i+.5)*9.5,z,9.29,.19,'#a68f7b',.31)
 }
 for(let x of [318,532])for(let z=175;z<257;z+=18)lamp(x,z)
 for(let x=61;x<600;x+=26){if(x<380||x>469)lamp(x,402)}
 g('grove')
 for(let [x,z,w,d] of [[354,163,25,11],[385,163,31,11],[453,163,28,10],[488,163,31,10],[353,187,29,12],[388,187,29,12],[367,236,35,21],[401,232,20,18],[470,225,41,20],[494,239,14,13],[469,182,51,4],[360,252,27,8],[394,251,34,8],[469,249,65,8],[272,299,62,13],[343,297,34,19],[344,355,33,18],[504,300,32,19],[505,356,34,15],[270,105,62,22],[329,112,36,17],[494,101,52,27],[275,220,43,29]])garden(x,z,w,d)
 promenade()
 for(let x of [369,481])for(let z of [277,257]){
  bed(x,z,80,2.77)
  for(let j=-22;j<=22;j++){
   let dx=x+j*1.72
   o(dx,1.08,z,1.56,.855+r()*.238,1.3,Math.abs(j)%11<3?'#5c7935':'#8c3433')
   o(dx+.28,1.464,z+.184,1.285,.591,.992,Math.abs(j)%11<3?'#789244':'#b65341')
   for(let s of [-1,1])o(dx,.835,z+s*1.065,1.31,.45,.426,pick(verdant[1].slice(1)))
  }
 }
 for(let [x,z,u,v] of [[245,281,361,281],[330,121,408,121],[242,367,350,367],[534,366,595,366],[79,56,222,56],[242,55,282,55],[438,134,504,134],[83,83,126,83],[169,85,215,85],[453,50,587,50],[538,271,595,271],[248,128,300,128],[542,141,601,141],[86,190,110,190],[136,190,160,190]]){strip((x+u)/2,z,u-x+4,4.3,'#88a354',.324,.35);row(x,z,u,v,5.6,4.8,false)}
 for(let x of [366,394,443,471]){
  bench(x,116.7,1)
  lamp(x+3.06,116.7)
 }
 for(let x of [336,412,432,507])for(let z of [160,185,233,248])lamp(x,z)
 for(let j=0;j<13;j++)for(let x of [303,312,533,603])tree(x,144+j*9.8,5.9,true)
 g('woods')
 for(let z of [38,44])row(40,z,608,z,5.2,8)
 for(let x of [39,47,611,617])row(x,54,x,387,5.31,8.9)
 for(let [x,z,w,d] of [[51,378,221,378],[72,142,224,142],[228,150,228,377],[235,61,235,118],[242,371,364,371],[490,371,606,371],[243,175,244,239],[314,139,314,272],[527,134,527,267],[538,127,601,127],[68,134,218,134],[319,130,410,130],[438,130,490,130],[347,119,395,119],[438,121,451,121]])row(x,z,w,d,4.6,8.5)
 for(let z of [252.3,310,183])row(178,z,223,z,5,6)
 for(let z of [389,397]){row(51,z,355,z,5.1,7,false);row(487,z,606,z,5.4,7,false)}
 for(let j=0;j<79;j++)o(45+r()*300,.65,388+r()*11,2.3,1.32,1.89,pick(green))
 g('parking')
 for(let z of [138,153,166,249,264,275]){
 strip(272,z,63,10.68,'#cbbba4',.15,.202)
 for(let j=0;j<19;j++){let x=242+j*3.33;paint(x,z,.14,5.7,white,.222)
 if(j%4===0)tree(x+1.62,z,5);else if(r()>.31)vehicle(x+1.58,z)}
 }
 g('canopy');shelter()
 gate();plaza()
}
