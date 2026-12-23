import {box as b,ball,cyl as cy,tri,group as g,rand as r,label} from './mesh.js'

// x increases east, z increases south. All the inner walkways share this axis.
const X=423.5,L=Math.PI/2, sides=[-1,1]
const wall='#cf9e8d',stone='#dec0aa',sand='#f0d7bc',trim='#fff4e2',ledge='#edd3bb',rust='#875e50',roof='#c6b8aa',
 dark='#283e49',glass='#355d6c',blue='#6e95a0',gold='#ffd36d',metal='#d6d6c9',ash='#c7bcb1',slate='#707576',iron='#394750',
 joint='#a1796b',lamp='#fff5cb',red='#aa2c24'
const panel=()=>['#203e4c','#345868','#3b5f6b','#446573','#4a7483','#274856'][Math.floor(r()*6)]

// Local facade coordinates. Positive depth always faces the exterior.
function plane(x,z,a=0){
 const s=Math.sin(a),c=Math.cos(a)
 const P=(u,y,v)=>[x+c*u+s*v,y,z-s*u+c*v]
 const B=(u,y,v,w,h,d,col,rz=0)=>b(...P(u,y,v),w,h,d,col,a,0,rz)
 // Flush reveals, granite joints, louvres and glazing bars share two triangles per strip.
 const Q=(u,y,v,w,h,col)=>{
  let A=P(u-w/2,y-h/2,v),D=P(u-w/2,y+h/2,v),B=P(u+w/2,y-h/2,v),C=P(u+w/2,y+h/2,v)
  tri(A,B,C,col);tri(C,D,A,col)
 }
 return {B,Q,P,a}
}
function shell(x,z,w,d,h,col=wall,base=.18,parapet=.78){
 const m=Math.ceil(w/10),n=Math.ceil(d/10),f=Math.ceil((h-base)/5)
 for(let j=0;j<m;j++)for(let k=0;k<n;k++)for(let i=0;i<f;i++)b(x-w/2+w*(j+.5)/m,base+(h-base)*(i+.5)/f,z-d/2+d*(k+.5)/n,w/m,(h-base)/f,d/n,col)
 b(x,base+.25,z,w+.14,.56,d+.14,base>1?stone:'#907768')
 b(x,h-.63,z,w+.29,.18,d+.3,rust);b(x,h-.27,z,w+.62,.48,d+.63,ledge)
 b(x,h+.04,z,w-.19,.18,d-.19,roof)
 for(let s of sides){
  b(x,h+parapet*.5,z+s*(d-.32)/2,w,parapet,.32,col)
  b(x+s*(w-.32)/2,h+parapet*.5,z,.32,parapet,d-.64,col)
  b(x,h+parapet+.05,z+s*(d-.32)/2,w+.14,.14,.46,trim)
  b(x+s*(w-.32)/2,h+parapet+.05,z,.46,.14,d-.78,trim)
 }
}
function joints({Q},w,h,low=.36,pitch=1.1,tint=joint){
 let ny=Math.round((h-low)/pitch),nx=Math.round(w/pitch)
 for(let i=1;i<ny;i++)Q(0,low+i*(h-low)/ny,.035,w,.021,tint)
 for(let i=1;i<nx;i++)Q(-w/2+i*w/nx,(h+low)/2,.041,.021,h-low,tint)
}
function windowBay({B,Q},u,y,w,h,near=true,pal=trim){
 B(u,y,.07,w+.22,h+.23,.19,near?'#b7b2a7':metal)
 B(u,y,.173,w+.11,h+.12,.057,pal)
 B(u,y,.204,w,h,.064,panel())
 Q(u,y+h*.34,.253,w-.03,h*.28,r()<.68?dark:glass)
 if(near){
  for(let s of sides)B(u+s*(w/2+.033),y,.242,.079,h+.115,.153,pal)
  B(u,y+h*.5+.022,.242,w+.11,.085,.141,pal)
  B(u,y-h*.5-.022,.242,w+.11,.085,.141,pal)
 }
 let n=w<1.46?2:w<2.64?3:4
 for(let k=1;k<n;k++)B(u+(k/n-.5)*w,y,.264,.07,h,.087,pal)
 B(u,y+h*.19,.306,w,.084,.093,pal)
 if(near){
  B(u,y-h*.5-.108,.178,w+.36,.117,.46,ledge)
  B(u,y+h*.5+.105,.121,w+.27,.089,.29,sand)
  Q(u,y-h*.5-.22,.066,w+.32,.106,'#947e71')
  if(w>2.05&&r()<.38){
   let d=r()<.5?1:-1
   Q(u+d*w*(.5-.5/n),y-h*.149,.274,w/n-.086,h*.643,'#77929a')
   B(u+d*w*(.5-.5/n),y-h*.45,.286,w/n-.055,.051,.069,metal)
  }
 }
}
function air({B,Q,P},u,y){
 B(u,y,.4,.99,.73,.6,'#efe6d6')
 B(u,y-.411,.39,1.13,.098,.81,slate)
 const hub=P(u-.1,y,.763)
 for(let k=0;k<12;k++){
  const p=t=>P(u-.1+.292*Math.cos(t*L/3),y+.292*Math.sin(t*L/3),.756)
  tri(hub,p(k),p(k+1),k%2?iron:'#57616a')
 }
 for(let k=-2;k<=2;k++)Q(u-.1,y+.093*k,.792,.51-Math.abs(k)*.05,.026,'#b5b6b0')
 Q(u+.314,y+.18,.747,.19,.076,'#34759e')
 Q(u+.314,y-.03,.747,.148,.026,slate)
 B(u-.101,y,.79,.124,.124,.049,'#e1dacc')
 for(let s of sides)B(u+s*.35,y-.512,.288,.089,.092,.567,'#6d7172')
}
function entry({B,Q},u,w,base=.33,canopy=true){
 B(u,base+1.57,.14,w+.31,3.3,.44,'#846c5f')
 B(u,base+1.56,.36,w,3.12,.15,dark)
 let n=Math.max(2,2*Math.round(w/2.28))
 for(let i=0;i<n;i++){
  const v=u+(i+.5-n/2)*w/n
  Q(v,base+1.22,.47,w/n-.065,2.32,i%3===0?glass:'#436777')
  B(v-w/n*.5,base+1.58,.48,.074,3.11,.095,metal)
  B(v,base+1.02,.531,w/n-.06,.105,.065,'#b24536')
  B(v+(i%2?-1:1)*(w/n*.5-.168),base+1.32,.617,.045,.65,.107,trim)
  B(v,base+.15,.52,w/n-.08,.21,.076,metal)
 }
 B(u+w/2,base+1.58,.48,.074,3.11,.095,metal)
 for(let y of [2.41,3.12])B(u,base+y,.48,w+.08,.094,.1,metal)
 if(canopy){
  B(u,base+3.45,1.14,w+1.1,.19,2.45,glass)
  for(let i=0;i<=n;i++)B(u+(i/n-.5)*(w+1.1),base+3.47,1.14,.074,.23,2.49,trim)
  B(u,base+3.41,2.42,w+1.29,.29,.15,sand)
  for(let s of sides)B(u+s*(w/2+.24),base+3.25,.84,.127,.24,1.75,slate)
 }
}
function front(F,w,h,f,mode='class',door=false,base=.24){
 const {B,Q}=F,near=mode!=='back',res=mode==='dorm',N=Math.max(1,Math.round((w-2)/(res?4.05:4.29))),step=(w-2)/N,fh=(h-base-.73)/f
 let m=Math.floor(N/2)
 for(let j=0;j<N;j++){
  const u=step*(j+.5-N/2),pw=step*(res?.52:.67)
  for(let i=0;i<f;i++){
   if(door&&i===0&&j===m){entry(F,u,step-.34,base+.095);continue}
   windowBay(F,u,base+(i+.52)*fh,pw,fh*.553,near)
  }
  if(j>0&&j%3===1&&near){
   let v=u-step*.5
   B(v,(h+base)/2,.145,.29,h-base,.36,res?stone:metal)
   B(v,(h+base)/2,.38,.123,h-base-.38,.134,trim)
   for(let i=0;i<f;i++){
    const y=base+i*fh+.58
    B(v,y,.4,.21,.105,.16,slate)
    if(i>0&&mode!=='public'&&mode!=='hall'){
     air(F,v+.67,y)
     if(!res)air(F,v-.67,y)
    }
   }
  }
 }
 if(near)for(let i=1;i<f;i++)Q(0,base+i*fh,.041,w,.044,res?joint:'#9c8b7b')
}
function curtain(F,w,h,cols,rows,base=.3){
 const {B,Q}=F
 B(0,base+h/2,.153,w,h,.32,'#214752')
 for(let j=0;j<cols;j++){
  for(let i=0;i<rows;i++)Q((j+.5-cols/2)*w/cols,base+(i+.5)*h/rows,.36,w/cols-.087,h/rows-.085,panel())
 }
 for(let j=0;j<=cols;j++)B((j/cols-.5)*w,base+h/2,.397,.108,h+.08,.157,metal)
 for(let i=0;i<=rows;i++)B(0,base+i*h/rows,.438,w+.2,i%2?.103:.24,.169,i%2?metal:ledge)
}
function plant(x,z,w,d,h,solar=false){
 let nx=Math.max(1,Math.floor((w-12)/3.7))
 if(solar){
  for(let k=-1;k<=1;k++){
   let v=z+k*d*.28
   b(x-2,h+.68,v-1,nx*3.7,.24,.31,slate)
   for(let j=0;j<nx;j++){
    let u=x+(j-(nx-1)/2)*3.7-2
    b(u,h+.92,v,3.62,.164,d*.243,'#274f68',0,.23)
    for(let i=-1;i<=1;i++)b(u+i*1.12,h+1.02,v,.046,.09,d*.245,blue,0,.23)
    b(u,h+.76,v+.93,3.63,.092,.065,blue,0,.23)
    b(u,h+.64,v-1,.17,1.04,.17,slate)
   }
  }
 }else{
  b(x,h+.47,z-d*.22,w*.6,.72,.83,metal)
  for(let j=-1;j<=1;j++){
   let u=x+j*w*.27,v=z-d*.22
   b(u,h+.65,v,2.5,1.19,2.42,ash)
   cy(u,h+1.28,v,.985,.18,slate,16);cy(u,h+1.392,v,.822,.085,iron,16)
   for(let k=0;k<4;k++)b(u,h+1.48,v,.062,.059,1.76,metal,k*Math.PI/4)
   cy(u,h+1.53,v,.256,.105,roof,10)
   for(let k=0;k<4;k++)b(u,h+.46+k*.17,v+1.235,2.05,.085,.097,slate)
  }
 }
 let c=x+w*.396
 b(c,h+1.35,z,5.25,2.6,d*.54,ash);b(c,h+2.7,z,5.59,.23,d*.54+.42,trim)
 b(c,h+1.2,z+d*.27,1.37,2.21,.2,slate)
 for(let j=-2;j<=2;j++)b(c+1.72,h+1.66+j*.1,z+d*.27,.92,.065,.13,dark)
}
function dorm(x,z,w,d,h,solar=true){
 shell(x,z,w,d,h,solar?'#ddc0ab':wall)
 front(plane(x,z+d/2),w,h,5,'dorm',true)
 front(plane(x,z-d/2,Math.PI),w,h,5,'back')
 for(let s of sides)front(plane(x+s*w/2,z,s*L),d,h,5,'back')
 plant(x,z,w,d,h,solar)
 for(let s of sides){
  let u=x+s*w*.343
  b(u,h/2,z+d/2+.58,3.12,h,.99,stone)
  curtain(plane(u,z+d/2+1.08),2.21,h-1.42,2,10,.61)
  b(u,h-.4,z+d/2+.79,3.66,.47,1.91,ledge)
 }
}

function mast(x,z,large){
 const y=large?15.73:15.28
 cy(x,(12.54+y)/2,z,.046,y-12.54,metal,8)
 ball(x,y+.04,z,.077,.077,.077,gold)

}
function cafeteria(){
 const h=12.2
 shell(400,77.75,109,34.5,h,ash)
 front(plane(400,60.5,Math.PI),109,h,2,'back')
 for(let [a,q] of [[345.5,X-9],[X+9,454.5]]){
  let x=(a+q)/2,w=q-a,s=x<X?-1:1,inner=X+s*9
  shell(x,102.25,w,14.5,h,ash)
  let F=plane(x-s*2.35,109.5)
  front(F,w-4.7,h,2,'hall')
  front(plane(x+s*w/2,85,L*s),49,h,2,'class')
  let {B,Q}=plane(inner+s*2.385,109.5)
  B(0,5.9,.05,4.75,11.43,.17,'#dad0c9')
  B(0,.82,.16,4.76,1.34,.27,'#b49579')
  for(let i=0;i<7;i++)for(let j of [-1,1]){
   let v=j*1.04,y=2.32+i*1.34
   B(v,y,.167,1.07,.8,.137,slate)
   for(let p=-1;p<=1;p++)Q(v+p*.269+.132,y,.273,.058,.8,metal)
   for(let p=-1;p<=1;p++)Q(v,y+p*.263+.127,.299,1.07,.068,metal)
  }
  for(let j=0;j<4;j++)air(plane(inner+s*(6.3+j*1.09),109.5),0,.87)
  joints(plane(inner,102.25,-s*L),14.5,11.65,.42,1.07,'#b4a69e')
  entry(plane(X+s*5.87,95),0,4.56,.54,false)
  windowBay(plane(X+s*6.05,95),0,7.36,3.98,2.52)
 }
 const lobby=plane(X,95)
 entry(lobby,0,6.51,5.38)
 label('食堂',X,9.85,95.34,.99,1.61,'#95492f')
 b(X,2.76,96.38,7.07,5.19,2.7,ash)
 for(let i=0;i<27;i++){
  let h=5.36-(i+1)*.178,z=97.72+(i+.5)*.454
  b(X,h/2,z,7.03,h,.455,'#d7c6b5')
  b(X,h-.034,z+.207,7.066,.077,.098,'#9b8876')
 }
 for(let s of sides){
  const x=X+s*3.57
  for(let y of [2.28,3.12,3.88])b(x,y,103.85,.126,y===2.28?.93:.086,13.3,y===2.28?ash:metal,0,.3737)
  for(let i=0;i<=9;i++)b(x,5.79-.534*i,97.72+i*1.362,.092,1.42,.09,metal)
 }
 for(let i=0;i<3;i++)b(X,.47-i*.118,110.22+i*.484,18.75+i*.65,.184,.582,ledge)
 b(X,9.34,108.36,18.27,3.92,.88,stone)
 b(X,9.34,108.86,17.92,3.53,.2,'#962d24')
 b(X,9.34,109.02,17.67,3.27,.14,'#dc3024')
 for(let [i,t] of ['国家富强民主文明和谐','社会自由平等公正法治','公民爱国敬业诚信友善'].entries()){
  for(let j=0;j<5;j++)label(t.slice(2*j,2*j+2),X-4.34+j*2.268,10.22-i*.9,109.159,.665,.881,'#ffde72')
 }
 // Gold ribbon ornament on both ends of the LED board.
 for(let s of sides)for(let j=0;j<3;j++)b(X+s*7.33,8.48+.351*j,109.15,2.08,.099,.063,gold,0,0,s*.188)
 b(X,11.89,107.8,18.33,1.17,4.15,ledge)
 b(X,12.58,107.8,18.53,.26,4.34,trim)
 for(let i=-3;i<=3;i++)mast(X+i*2.58,109.06,!i)
 for(let s of sides)plant(400+s*26,84.6,49,22,h)
 for(let i=0;i<10;i++)for(let z of [69.2,89.87]){
  let x=353+i*10.4
  b(x,h+.406,z,3.85,.56,3.56,sand)
  b(x,h+.768,z,3.46,.17,3.22,blue)
  for(let s of [-1,0,1]){
   b(x+1.66*s,h+.89,z,.118,.123,3.35,trim)
   b(x,h+.917,z+1.57*s,3.36,.129,.124,metal)
  }
 }
}

function column(x,z,h,w=.84,tone=ash,tiled=false){
 b(x,h/2,z,w,h,w,tone)
 b(x,.64,z,w+.14,.77,w+.14,'#96877c')
 b(x,1.05,z,w+.19,.11,w+.19,ledge)
 b(x,h-.41,z,w+.19,.71,w+.19,tone)
 if(tiled)for(let a of [0,L,-L,Math.PI]){
  let s=Math.sin(a),c=Math.cos(a)
  let {Q}=plane(x+w*s/2,z+w*c/2,a)
  for(let i=1;i<5;i++)Q(w*(i/5-.5),h/2+.24,.024,.014,h-.83,'#968c81')
  for(let y=1.48;y<h-.89;y+=.57)Q(0,y,.031,w,.015,'#9b8e82')
 }
}
function skylight(x,z,y,w,d){
 b(x,y,z,w,.29,d,'#9cbcb6')
 for(let s of [-1,0,1]){
  b(x+s*w/2,y+.09,z,.132,.36,d+.11,trim)
  b(x,y+.13,z+s*d/2,w+.17,.37,.133,trim)
 }
 for(let s of sides)b(x,y+.205,z,.077,.124,Math.hypot(w,d),metal,s*Math.atan(w/d))
}
function corridor(x,z,len,w=7,top=17.6,central=false){
 const deck=top-4.92,seq=Math.round(len/9.93),pitch=len/seq,a=z-len/2
 for(let y of [deck,top]){
  b(x,y,z,w,.63,len,ash)
  for(let s of sides)b(x+s*(w/2-.078),y+.26,z,.29,.228,len+.06,ledge)
 }
 for(let i=0;i<=seq;i++){
  const p=a+i*pitch
  for(let s of sides)column(x+s*(w/2-.61),p,top,.81,ash,central)
  b(x,deck-.531,p,w-.14,.54,.67,metal)
  b(x,top-.54,p,w-.14,.51,.61,ash)
 }
 for(let i=0;i<seq;i++){
  const p=a+(i+.5)*pitch
  skylight(x,p,top+.52,w*.52,pitch*.507)
  for(let s of sides){
   const u=x+s*(w/2-.31)
   b(u,deck+1.49,p,.127,.122,pitch,metal)
   b(u,deck+.576,p,.086,.099,pitch,slate)
   let n=central?32:17
   for(let j=0;j<n;j++)b(u,deck+.934,p+pitch*((j+.5)/n-.5),.059,1.128,.059,slate)
   if(central){
    b(x+s*2.7,deck-.428,p,.65,.245,2.52,iron)
    b(x+s*2.7,deck-.568,p,.512,.129,2.31,lamp)
    b(x+s*4.02,3.8,p-pitch/2,.12,1.06,.39,slate)
    b(x+s*3.925,3.8,p-pitch/2,.085,.89,.28,lamp)
   }
  }
 }
}
function promenade(){
 corridor(X,204.75,102,10.05,17.92,true)
 for(let [x,z] of [[331,206],[515.5,196]]){
  for(let [a,q] of [[153.78,z-10.81],[z+10.81,258.57]]){g('link'+x+(a<155?'N':'S'));corridor(x,(a+q)/2,q-a,7.23)}
 }
 for(let [x,z,w] of [[414.53,206,8.17],[431.37,196,5.87]]){
  g(x<420?'linkL':'linkR');for(let y of [12.94,17.87])b(x,y,z,w,.63,7.36,stone)
  for(let s of sides){
   b(x,14.4,z+s*3.57,w,.13,.097,trim)
   for(let i=0;i<16;i++)b(x+w*((i+.5)/16-.5),13.83,z+s*3.57,.065,1.19,.069,slate)
  }
 }
 for(let s of sides){
  g('bridge');const u=X+s*6.92
  for(let z of [162,177])column(u,z,17.87,1.04,ash,true)
  b(u,12.875,169.5,3.816,.67,15.77,ash)
  b(u,17.87,169.5,3.816,.66,15.77,ash)
  b(u+s*1.61,14.39,169.5,.1,.132,15.62,metal)
  for(let j=0;j<52;j++)b(u+s*1.61,13.814,161.84+j*.301,.06,1.21,.06,slate)
 }
 b(X,.274,208,10.46,.17,136,'#c9b9a7')
 for(let s of sides){
  b(X+s*3.43,.372,208,.16,.042,136,'#997969')
  b(X+s*3.11,.374,208,.065,.044,136,'#a78e7a')
 }
 for(let j=0;j<112;j++)b(X,.365,140.5+j*1.21,6.1,.035,.026,'#ab9786')
 for(let j=-2;j<=2;j++)b(X+j*1.22,.369,208,.025,.037,136,'#af9f8c')
 // Display cases and paired benches beside the path.
 for(let s of sides)for(let z of [168.9,189.45,220.12,240.55]){
  const u=X+s*4.59
  let {B,Q}=plane(u,z,-s*L)
  B(0,2.13,0,5.67,2.27,.23,'#785044')
  B(0,2.13,.124,5.46,2.069,.074,'#f3d9ac')
  for(let v of [-2.56,2.56]){
   B(v,1.26,-.016,.138,2.08,.181,iron)
   B(v,.435,0,.33,.2,.55,slate)
  }
  B(0,3.389,.132,5.99,.19,.79,'#854234')
  Q(0,2.926,.211,5.33,.342,red)
  if(z===220.12||z===168.9)label('润心泽行文化长廊',u-s*.264,2.934,z,.238,.416,'#ffe9b6',-s*L)
  else for(let j=-4;j<=4;j++)Q(j*.5,2.925,.249,.38,.07,gold)
  for(let j=-1;j<=1;j++){
   let v=j*1.733
   Q(v,1.975,.211,1.594,1.315,'#fff4d5')
   Q(v,2.229,.24,1.346,.593,j===0?blue:'#b8bca9')
   for(let k=0;k<4;k++)Q(v,1.492+k*.095,.25,1.29-.064*(k%2),.033,'#9a6953')
  }
  for(let k=-2;k<=2;k++)B(3.43,.867,k*.113,2.77,.094,.093,'#92543e')
  for(let q of [-1.13,1.13])B(3.43+q,.601,0,.17,.47,.619,iron)
 }
}
function portal(){
 for(let s of sides){
  let x=X+s*6.09
  let F=plane(x,147,-s*L)
  F.B(0,6.39,.015,13.06,12.46,.119,'#d4d0c8')
  F.B(0,1.003,.128,13.17,1.37,.17,'#836e5d')
  for(let j=0;j<3;j++)for(let i=0;i<15;i++)F.B(-6.3+i*.882+j%2*.34,.57+j*.451,.22,.85,.427,.204+r()*.102,r()<.5?'#bca28d':'#ac9485')
  F.B(0,1.713,.246,13.26,.147,.46,sand)
  for(let k=0;k<81;k++)F.Q(0,1.81+k*.134,.108,13,.022,'#aba69e')
  for(let k=0;k<27;k++)F.Q(-6.41+k*.49,7,.115,.013,10.58,'#bdb3ac')
  column(X+s*4.03,140.95,12.81,.92,'#d6c9b6',true)
  column(X+s*4.03,152.63,12.81,.92,'#d6c9b6',true)
 }
 shell(X,147,12.15,13,21,ash,12.65)
 for(let s of sides)front(plane(X,147+s*6.5,s>0?0:Math.PI),12,21,2,'back',false,12.77)
 for(let z of [141,146.82,152.74]){
  b(X,12.25,z,12.22,.64,.76,stone)
  b(X,12.009,z,2.61,.251,.49,slate)
  b(X,11.86,z,2.31,.1,.34,lamp)
 }
}

function granite(F,w,h){
 const {B,Q}=F
 joints(F,w,h,.45,1.076)
 const n=Math.round(w/4.64),pitch=w/n
 for(let j=0;j<n;j++){
  const u=(j+.5-n/2)*pitch
  for(let k=0;k<4;k++){
   let fh=(h-4.1)/4
   windowBay(F,u,.52+fh*(k+.5),pitch*.433,fh*.531)
  }
  for(let s of sides){
   const a=u+s*pitch*.362
   B(a,(h-3.54)*.5,.098,.52,h-4.91,.132,'#54433f')
   for(let p of sides)B(a+p*.301,(h-3.54)*.5,.119,.097,h-4.877,.319,wall)
   for(let i=0;i<18;i++){
    const y=1.25+i*(h-5.22)/18
    Q(a,y,.193,.415,.678,i%2?dark:'#75584f')
    B(a,y+.42,.21,.56,.154,.156,wall)
   }
  }
  for(let i=-1;i<=1;i++){
   let v=u+i*pitch/3
   B(v,h-2.12,.166,.841,1.72,.309,'#785647')
   Q(v,h-2.12,.343,.691,1.432,metal)
   Q(v,h-2.12,.377,.576,1.273,dark)
   Q(v,h-1.92,.403,.576,.068,metal)
   B(v,h-3,.174,.973,.13,.414,stone)
  }
 }
 B(0,h-3.17,.302,w,.102,.771,'#855949')
 B(0,h-.68,.29,w+.176,.48,1.134,wall)
 B(0,h-.366,.384,w+.312,.148,1.279,ledge)
}
function endTower(x,z,h,w=13){
 shell(x,z,w,18.99,h,wall)
 for(let s of sides){
  let F=plane(x,z+s*9.495,s>0?0:Math.PI)
  joints(F,w,h)
  curtain(F,5.87,h-2.8,5,10,1.36)
  let A=plane(x+s*w/2,z,s*L)
  joints(A,18.99,h)
  curtain(A,7.23,h-3.01,5,10,1.32)
 }
}
function teaching(){
 for(let s of sides){
  let x=X+s*53.5
  shell(x,266,70,14,23)
  granite(plane(x,273),70,23)
  front(plane(x,259,Math.PI),70,23,5,'class',true)
  endTower(X+s*95,263.5,23.18)
  let u=x+s*5.12
  b(u,2.69,273.71,6.03,5.24,1.28,wall)
  entry(plane(u,274.35),0,4.914,.27)
  windowBay(plane(u,274.35),0,4.593,4.31,.91)
  b(u,5.374,274.13,6.54,.37,2.58,stone)
  for(let j=-3;j<=3;j++){
   let p=x+j*8.15
   b(p,24.38,271,.152,1.173,.16,'#9b7955')
   b(p,24.747,269.467,.121,.121,4.01,'#8e7459',0,-.461)
  }
  b(x,24.26,271,66,.122,.16,'#ad8963')
  for(let j=-5;j<=5;j++){
   let p=x+j*5.81
   b(p,23.46,260.3,.092,.863,.092,slate)
   b(p,23.72,269.95,.064,1.176,.064,slate)
  }
  b(x,24.292,269.95,58.44,.079,.102,slate)
  for(let k=0;k<2;k++)b(x,23.476+k*.331,260.3,58.4,.079,.102,slate)
  for(let k=-13;k<=13;k++)b(x+k*2.51,23.163,265.94,.04,.021,10.96,'#a49183')
  for(let k=-2;k<=2;k++)b(x,23.174,265.94+k*1.98,68.43,.02,.036,'#a49183')
  label(s<0?'为全人素养之达成':'为生命境界之提升',x,25.79,271.09,3.75,8.15,gold)
  const v=X+s*15
  shell(v,265.5,7,19,29.3,wall,.18,.07)
  for(let t of sides){
   let F=plane(v,265.5+t*9.5,t>0?0:Math.PI)
   joints(F,7,29.26)
   for(let j=0;j<5;j++)windowBay(F,-s*t*.065,2.45+j*4.4,1.652,2.054)
  }
  let F=plane(X+s*11.5,265.5,-s*L)
  joints(F,19,28.8)
  entry(F,s*2.9,5.4,.51)
  for(let j=0;j<2;j++)for(let i=-1;i<=1;i++)windowBay(F,i*5.12,6.579+j*4.05,1.47,1.83)
  for(let j=0;j<4;j++)column(X+s*3.93,258+j*4.63,13.43,1.028,wall,true)
 }
 for(let z of [256.31,274.69]){
  b(X,27.866,z,23,2.91,.62,wall)
  b(X,29.391,z,23.16,.145,.796,ledge)
  joints(plane(X,z+(z>265?.31:-.31),z>265?0:Math.PI),23,29.31,26.42)
 }
 for(let s of sides)b(X+s*11.41,27.86,265.5,.24,2.94,17.76,wall)
 for(let y of [13.52,18.6,23.49])b(X,y,262,23.04,.529,9.17,stone)
 b(X,13.43,269.51,22.94,.39,6.33,stone)
 for(let z of [258.12,262.645,267.26,271.886]){
  b(X,13.012,z,23.01,.57,1.07,wall)
  for(let x of [-7,0,7]){
   b(X+x,12.612,z,1.419,.242,.55,iron)
   b(X+x,12.463,z,1.202,.061,.421,lamp)
  }
 }
 b(X,18.68,270.76,22.93,10.22,1.7,stone)
 b(X,18.68,271.694,21.93,9.32,.293,'#632d2a')
 b(X,18.68,271.95,21.36,8.824,.25,'#cb2622')
 label('东营市胜利第一中学',X,19.92,272.165,1.898,2.11,'#fff2b0')
 label('青春正当时',X,17.17,272.165,1.17,1.77,'#ffeead')
 for(let j=-8;j<=8;j++)b(X+j*1.131,15.11,272.151,.62,.086,.055,gold)
 b(X,.306,265.57,22.93,.346,18.94,'#d7c4ae')
 for(let i=0;i<4;i++)b(X,.415-i*.079,275.29+i*.587,23.33,.164,.59,ledge)
}
function entrance(x,z,w,h,s){
 let F=plane(x,z,s*L),{B}=F
 curtain(F,w,h-.94,Math.round(w/1.76),9,.52)
 for(let j=-1;j<=1;j++)entry(plane(x+s*.49,z+j*w*.29,s*L),0,5.94,.681,false)
 for(let j=0;j<4;j++)B(0,.614-j*.114,3.03+j*.98,w+2+j*.45,.156,1.03,ledge)
 B(0,.415,1.39,w+2,.553,2.562,ledge)
 for(let i=-2;i<=2;i++){
  const u=x+s*3.77,v=z+i*w*.226
  cy(u,h/2,v,.512,h-1,wall,20)
  for(let [y,r,d,c] of [[.82,.76,.39,ash],[1.11,.646,.213,stone],[h-1.56,.669,.36,stone],[h-1.274,.781,.236,ledge]])cy(u,y,v,r,d,c,20)
 }
 B(0,h-.731,2.22,w+3,1.519,6.09,stone)
 B(0,h+.124,2.22,w+3.41,.234,6.42,ledge)
 for(let j=-3;j<=3;j++)B(j*3.927,h-1.602,2.62,.867,.231,.77,lamp)
}
export function buildings(){
 g('west');dorm(192,70,64,16,21);g('westB');dorm(192,115,64,16,21);g('westC');dorm(260,68,54,16,21);g('westLink');corridor(159,92.5,28.61,6,12.4)
 g('north');for(let z of [72,119]){g(z===72?'north':'northB');dorm(108,z,47,13,20)}g('northLink');corridor(133.68,95.5,46.6,6,13)
 g("northC");shell(53,103,23,48,13,stone);front(plane(64.5,103,L),48,13,3,'public',true);plant(53,103,23,48,13)
 g('east');for(let [x,z,w] of [[498,64,50],[567,63,59],[567,107,59]]){g(x===498?'east':(z===63?'eastB':'eastC'));dorm(x,z,w,17,22)}
 g("eastLink");corridor(594,85,26.47,7,13)
 g('hall');cafeteria()
 g('annex');dorm(573,193,62,21,19,false)
 g('rear')
 for(let [a,q] of [[334.5,X-6.075],[X+6.075,508.5]]){
  let x=(a+q)/2,w=q-a
  shell(x,147,w,13,21,ash)
  granite(plane(x,153.5),w,21)
  front(plane(x,140.5,Math.PI),w,21,5,'class',true)
  plant(x,147,w,13,21)
 }
 endTower(328,147,21.1);endTower(515,147,21.1)
 portal()
 g('middle')
 for(let [x,z] of [[367,206],[478,196]]){
  g(x===367?'middle':'middleB');shell(x,z,87,21,21,ash)
  front(plane(x,z+10.5),87,21,5,'class',true)
  front(plane(x,z-10.5,Math.PI),87,21,5,'class',true)
  plant(x,z,87,21,21)
  for(let s of sides){
   let F=plane(x+s*43.5,z,s*L)
   front(F,21,21,5,'class',true)
   F.B(0,20.36,.231,21.32,.335,.678,trim)
  }
 }
 g('bridge');promenade()
 g('main');teaching()
 g('art')
 shell(285,332,77,51,15,stone);shell(260,332,16,36,19,wall,15.12);plant(285,332,49,42,15)
 entrance(323.5,332,29,14,1)
 front(plane(285,357.5),77,15,3,'public')
 front(plane(285,306.5,Math.PI),77,15,3,'back')
 front(plane(246.5,332,-L),51,15,3,'back')
 joints(plane(323.5,332,L),51,15)
 label('艺术馆',323.686,10.2,351,1.85,2.42,'#986330',L,true)
 g('library')
 for(let z of [304,348]){
  shell(565,z,78,16,17,stone)
  let s=z===304?-1:1
  front(plane(565,z+s*8,s>0?0:Math.PI),78,17,4,'public')
  front(plane(565,z-s*8,s>0?Math.PI:0),42,17,4,'back')
  plant(565,z,58,16,17)
  joints(plane(526,z,-L),16,17)
 }
 for(let x of [535,595]){
  shell(x,326,18,28,17,stone)
  let s=x===535?1:-1
  front(plane(x+s*9,326,s*L),28,17,4,'public')
 }
 front(plane(604,326,L),60,17,4,'back')
 entrance(526,326,27,16,-1)
 label('图书馆',525.827,11,351,1.85,2.45,'#986330',-L,true)
}
