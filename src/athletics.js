// West campus, surveyed visually from DJI 0517 / 0519 / 0375.
// Unit coordinates are shared with the campus model. Flat paint is batched as triangles.
export function athletics(api) {
  const {box, cyl, tri, group} = api
  const pi = Math.PI, tau = 2*pi
  const snow='#fffcf0', zinc='#a4b0b5', steel='#495a61', stone='#e1d5c9', shadow='#354148'
  const red='#b95046', jade='#27856d', darkGreen='#146f5a', orange='#e7551d'
  function quad(a,b,c,d,color) {tri(a,b,c,color);tri(c,d,a,color)}
  function slab(x,y,z,w,d,c) {
    const u=w/2,v=d/2
    quad([x-u,y,z-v],[x-u,y,z+v],[x+u,y,z+v],[x+u,y,z-v],c)
  }
  function paintRect(x,y,z,w,d,l=.11,c=snow) {
    for (const s of [-1,1]) {
      slab(x+s*w/2,y,z,l,d-l,c)
      slab(x,y,z+s*d/2,w+l,l,c)
    }
  }
  function stroke(x0,z0,x1,z1,y,w,c) {
    const dx=x1-x0,dz=z1-z0,g=.5*w/Math.hypot(dx,dz),u=g*dz,v=-g*dx
    quad([x0+u,y,z0+v],[x0-u,y,z0-v],[x1-u,y,z1-v],[x1+u,y,z1+v],c)
  }
  function arc(x,y,z,r,a,b,w,c,n) {
    n=n||Math.max(8, Math.ceil((b-a)*Math.max(6,Math.sqrt(r)*5)))
    const pt=(t,rr)=>[x+rr*Math.cos(t),y,z+rr*Math.sin(t)]
    let p=pt(a,r-w/2), q=pt(a,r+w/2)
    for(let i=1;i<=n;i++){
      const t=a+(b-a)*i/n, u=pt(t,r-w/2),v=pt(t,r+w/2)
      quad(q,p,u,v,c);p=u;q=v
    }
  }
  function disk(x,y,z,r,c,n=32) {
    const p=t=>[x+Math.cos(t)*r,y,z+Math.sin(t)*r]
    for(let i=0;i<n;i++) tri([x,y,z],p((i+1)*tau/n),p(i*tau/n),c)
  }
  function pole(x,y,z,h,c=zinc,r=.055) {cyl(x,y+h/2,z,r,h,c,8)}
  function lamp(x,z){
    pole(x,0,z,8.45,'#dee0da',.095)
    pole(x,0,z,.58,zinc,.235)
    box(x,8.46,z,2.89,.128,.12,'#d3d7d2')
    for(const s of [-1,1]){
      box(x+s*1.44,8.51,z,.83,.207,.44,steel)
      box(x+s*1.44,8.39,z,.712,.063,.387,'#fff5cc')
    }
  }

  group('stadium')
  // A 400 m oval surrounding the striped turf. The longer west straight doubles as a sprint chute.
  const cx=126.25, cz=288.9, straight=84.4, r=36.48, lane=1.22, track='#c35c4e'
  box(125.35,.055,286.7,98.7,.11,181.8,track)
  box(72.3,.055,289.5,7.4,.11,151.8,track)
  box(72,.055,204.75,8,.11,17.7,'#d6c6b6')
  box(72,.055,371.5,8,.11,12.2,'#d6c6b6')
  box(60.3,.039,286.75,15.4,.078,181.7,'#c7b7a3')
  lamp(66.8,199.7)
  lamp(68.32,373.8)
  box(174.05,.137,282.7,1.3,.052,189,'#437796')
  for(let i=0;i<8;i++){
    const m=r+lane*(i+.5), color=i%2?'#b64b43':'#bf5348'
    for(const s of [-1,1]){
      const a=s===-1?pi:0
      arc(cx,.149,cz+s*straight/2,m,a,a+pi,lane,color,98)
      slab(cx+s*m,.149,cz,lane,straight,color)
    }
  }
  for(let i=0;i<=8;i++) {
    const m=r+i*lane
    for(const s of [-1,1]){
      const a=s===-1?pi:0
      arc(cx,.214,cz+s*straight/2,m,a,a+pi,.122,'#fce2d1',98)
      slab(cx+s*m,.214,cz,.122,straight,'#fce2d1')
    }
    slab(cx-m,.214,cz-53,.122,21.6,snow)
    slab(cx-m,.214,cz+50.6,.122,16.8,snow)
    if(i===8) break
    for (const s of [-1,1]) {
      const t=pi-.091-i*.087, x1=cx+m*Math.cos(t),x2=cx+(m+lane)*Math.cos(t)
      const z1=cz+straight*s/2+m*s*Math.sin(t),z2=z1+lane*s*Math.sin(t)
      stroke(x1,z1,x2,z2,.23,.105,snow)
      for(const dist of [13,26,40]) slab(cx+s*(m+lane*.5),.24,cz+s*dist,.43,.135,'#eccb62')
    }
  }
  for(const dz of [-60,-51,-48,40,50,52.5,55])slab(cx-r-4*lane,.214,cz+dz,8*lane,.13,snow)
  // Hand-drawn lane numerals retain their silhouettes at aerial scale.
  for(const [i,mask] of ['bc','abged','abgcd','fgbc','afgcd','afgecd','abc','abcdefg'].entries()) {
    const x=cx-r-(i+.5)*lane, z=cz-61.5
    const segments={a:[0,-.62,.64,.105], b:[.28,-.31,.1,.55], c:[.28,.31,.1,.55],
      d:[0,.62,.64,.105],e:[-.28,.31,.1,.55],f:[-.28,-.31,.1,.55],g:[0,0,.64,.1]}
    for(const key of mask) {
      const [u,v,w,d]=segments[key];slab(x+u,.224,z+v,w,d,snow)
    }
  }
  for(const s of [-1,1]){
    const end=cz+straight/2
    const vertex=(a,d)=>[cx+s*a,.165,end+d]
    const p=vertex(3,14),q=vertex(28,14)
    let prev=q
    for(let j=0;j<=11;j++){
      const a=.45+.89*j/11, v=vertex(34*Math.cos(a),34*Math.sin(a))
      if(s<0)tri(p,prev,v,'#a2956b');else tri(v,prev,p,'#a2956b')
      prev=v
    }
    disk(cx+s*27.3,.236,end+14.1,.9,'#e5c9ac',20)
  }
  for(let i=0;i<=7;i++)slab(cx,.185,cz-59.3-i*1.1,27,.078,'#f1c4b8')
  for(const s of [-1,1]) slab(cx+s*13.5,.185,cz-62.6,.07,8.05,'#f1c4b8')
  // Football markings: break arcs, 6/18-yard boxes, corners, and open goal frames.
  const turf=['#387d49','#599749','#397e47','#58954b','#3f814b','#5c9b50']
  for(let i=0;i<27;i++)slab(cx,.18,cz+(i-13)*4,68.1,4,turf[i%6])
  const grassY=.25
  paintRect(cx,grassY,cz,66,105,.156)
  slab(cx,grassY,cz,66,.15,snow)
  arc(cx,grassY,cz,9.15,0,tau,.15,snow,85)
  disk(cx,grassY,cz,.19,snow,14)
  for(const s of [-1,1]) {
    const z=cz+s*52.5, t=s===-1?pi/2:1.5*pi, b=Math.acos(5.5/9.15)
    arc(cx,grassY,z-s*11,9.15,t-b,t+b,.15,snow,38)
    disk(cx,grassY,z-s*11,.17,snow,14)
    for(const [w,d] of [[40.3,16.5],[18.3,5.5]]) {
      for(const f of [-1,1])slab(cx+f*w/2,grassY,z-s*d/2,.15,d,snow)
      slab(cx,grassY,z-s*d,w,.15,snow)
    }
    for(const f of [-1,1]) {
      const a=s===-1?(f>0?pi/2:0):(f>0?pi:3*pi/2)
      arc(cx+f*33,grassY,z,1,a,a+pi/2,.125,snow)
      const px=cx+f*3.66
      pole(px,.18,z,2.49,snow,.074)
      pole(px,.18,z+s*1.71,2.49,snow,.05)
      for(const yy of [.235,2.64])box(px,yy,z+s*.855,.106,.106,1.76,snow)
      for(let n=1;n<=4;n++)box(px,.21+n*.485,z+s*.855,.022,.022,1.7,'#dae4e7')
    }
    box(cx,2.64,z,7.4,.146,.146,snow)
    for(const yy of [.235,2.64])box(cx,yy,z+s*1.71,7.42,.11,.11,snow)
    for(let n=-8;n<=8;n++)box(cx+n*.414,1.41,z+s*1.71,.022,2.4,.022,'#e8e6d7')
    for(let n=1;n<=5;n++)box(cx,.2+n*.398,z+s*1.71,7.25,.022,.022,'#e8e6d7')
  }

  group('stands')
  // West bleachers, alternating bench bays and a roofed central rostrum.
  const mid=289.3
  box(60.1,1.54,mid,15.25,3.08,157.8,'#cbb6a5')
  box(60.7,3.08,mid,16.7,.43,158.1,'#ddcabd')
  box(68.97,2.95,mid,.23,.55,158.2,'#a36b57')
  box(52.65,5.68,mid,.47,5.98,157.8,stone)
  for(let j=-4;j<=4;j++) {
    const z=mid+j*17.48
    const seat=['#ddc4ae','#aa4540','#48855c','#3178ba','#ffddbb'][Math.abs(j)]
    box(67.77,1.35,z,.25,2.7,2.24,shadow)
    for(const d of [-1,1])box(67.86,1.4,z+1.21*d,.33,2.8,.21,stone)
    box(67.86,2.67,z,.33,.22,2.45,stone)
    for(let i=0;i<12;i++) {
      const x=65.53-i*1.03,h=.43*(1+i)
      box(x,3.255+h/2,z,1.03,h,17.47,'#be9987')
      box(x,3.29+h,z,1.04,.104,17.45,'#e6d8c9')
      box(x+.21,3.45+h,z,.56,.26,15.44,seat)
      box(x-.06,3.61+h,z,.11,.28,15.44,seat)
      for(const s of [-1,1])box(x+.765,3.24+(h-.2)/2,z+s*8.16,.51,h-.2,1.15,stone)
      if(i%2===0) pole(x,3.3+h,z+7.89,1.02,steel,.053)
    }
    for(let i=0;i<2;i++)box(59.78,6.96-i*.43,z+7.89,13.21,.066,.066,zinc,0,0,-.395)
    for(let k=-4;k<=4;k++) pole(68.69,3.3,z+k*1.91,.95,steel,.052)
  }
  for(const y of [3.78,4.25])box(68.69,y,mid,.093,.085,157.65,zinc)
  for(const s of [-1,1]) {
    box(60.1,6.93,mid+s*78.68,13.85,.42,.52,stone,0,0,-.394)
    for(let i=0;i<6;i++)box(65.68-i*2.18,3.23+(.9+i*.87)/2,mid+s*78.72,2.18,.9+i*.87,.48,stone)
  }
  box(53.44,9.82,mid,3.7,4.41,29.3,'#d6c2b7')
  box(55.46,10.31,mid,.29,2.67,28.6,'#355062')
  for(let n=-7;n<=7;n++)box(55.7,10.31,mid+1.97*n,.17,2.77,.12,zinc)
  for(const s of [-1,1]){
    const z=mid+15.28*s
    box(65,8.24,z,.54,9.65,.55,stone)
    box(54.35,10.12,z,.61,5.65,.66,stone)
    box(59.5,12.83,z,17.6,.54,.54,'#c9b5a6')
  }
  box(59.65,13.35,mid,18.25,.63,34.2,'#efe1d6')
  box(59.65,13.71,mid,17.81,.15,33.8,'#bbb5af')
  for(let i=-15;i<=15;i++)box(59.65,13.82,mid+i,17.8,.1,.065,'#d7d4ce')
  for(const s of [-1,1]) {
    box(66.95,14.21,mid+14.44*s,1.32,.84,.81,'#414a54',0,0,-.31)
    for(let i=0;i<3;i++)box(67.67,14.03,mid+14.44*s+(i-1)*.235,.05,.61,.18,'#eef1c3')
  }

  group('courts')
  // Twin banks of six basketball courts plus racket courts, volleyball and fitness stations.
  const sand='#cdbbad', dark='#22566d',courtY=.253
  lamp(221.95,148.43)
  box(199.86,.047,282.2,50.36,.094,190.4,'#b75c4c')
  for(const z of [252.3,310]) {
    box(199.86,.14,z,50.36,.1,6.04,sand)
    for(let i=0;i<10;i++) {
      box(178+i*4.92,.208,z,2.37,.062,2.7,'#a69174')
      paintRect(178+i*4.92,.287,z,2.37,2.7,.16,'#d6cebc')
    }
  }
  for (const z of [218.33,344.76]) {
    slab(199.86,.15,z,50.36,.31,'#813f36')
    for(const dz of [-15.75,15.75])for(const x of [184.75,201.03,217.31])
      basketball(x,z+dz)
  }
  function basketball(x,z) {
    slab(x,.146,z,15.18,28.68,jade)
    paintRect(x,courtY,z,14.58,28,.108)
    disk(x,.194,z,1.82,red)
    arc(x,courtY,z,1.82,0,tau,.102,snow,42)
    slab(x,courtY,z,14.58,.099,snow)
    for (const s of [-1,1]) {
      const rimZ=z+s*12.42,boardZ=z+s*12.79,baseZ=z+s*14.95
      const t=s>0?1.5*pi:.5*pi, b=pi*.424
      slab(x,.194,z+s*11.1,4.86,5.8,red)
      paintRect(x,courtY,z+s*11.1,4.86,5.8,.106)
      arc(x,courtY,z+s*8.2,1.8,t-pi/2,t+pi/2,.092,snow,24)
      arc(x,courtY,rimZ,1.25,t-pi/2,t+pi/2,.092,snow,20)
      arc(x,courtY,rimZ,6.75,t-b,t+b,.11,snow,44)
      for(const f of [-1,1]) {
        slab(x+f*6.56,courtY,z+s*12.4,.11,3.2,snow)
        for(let i=0;i<4;i++)slab(x+f*2.54,courtY,z+s*(9.04+.92*i),.2,.115,snow)
      }
      // Cantilever supports with bracing, painted target outlines, ring and net.
      box(x,.39,baseZ,1.46,.41,1.34,darkGreen)
      box(x,.61,baseZ,1.25,.14,1.22,'#53b598')
      box(x,1.84,baseZ,.27,2.7,.34,darkGreen,0,-s*.11)
      box(x,3.26,baseZ-s*1.14,.23,.24,2.22,'#3ea47b',0,s*.143)
      box(x,2.66,baseZ-s*.82,.12,.17,1.94,darkGreen,0,s*.77)
      for(const f of [-1,1]){
        box(x+f*.9,3.67,boardZ,.075,1.18,.085,snow)
        box(x,3.67+f*.56,boardZ,1.84,.072,.085,snow)
        box(x+f*.31,3.49,boardZ,.057,.45,.09,snow)
        box(x,3.49+f*.21,boardZ,.64,.055,.09,snow)
      }
      box(x,3.23,boardZ-.1*s,.13,.06,.24,orange)
      arc(x,3.24,rimZ,.239,0,tau,.061,orange,16)
      arc(x,2.88,rimZ,.171,0,tau,.027,snow,12)
      for(let j=0;j<8;j++){
        const t=j*pi/4
        box(x+.19*Math.cos(t),3.065,rimZ+.19*Math.sin(t),.025,.36,.025,snow)
      }
    }
  }
  function net(x,z,w,h) {
    for(const s of [-1,1]){
      pole(x+s*w/2,.11,z,h+.16,dark,.076)
      box(x+s*w/2,.23,z,.48,.24,.77,dark)
    }
    for(let yy=0;yy<8;yy++)box(x,h-.1*yy,z,w,yy===0?.07:.027,.04,yy===0?snow:steel)
    const n=Math.ceil(w/.31)
    for(let i=1;i<n;i++)box(x-w/2+i*w/n,h-.35,z,.023,.7,.022,steel)
  }
  for(const x of [203.06,218.22])for(const z of [267.75,293.61]){
    slab(x,.154,z,9.6,18.6,'#648f83')
    paintRect(x,.224,z,9,18,.108)
    for(const m of [-3,0,3])slab(x,.224,z+m,9,.112,snow)
    net(x,z,10.12,2.54)
  }
  for(const x of [182.76,191.38]){
    const z=267.75
    slab(x,.154,z,6.62,14.06,'#608c79')
    paintRect(x,.224,z,6.1,13.4)
    for(const s of [-1,1]) {
      slab(x+s*2.59,.224,z,.095,13.4,snow)
      slab(x,.224,z+s*4.34,.097,4.72,snow)
      for(const m of [1.98,5.93])slab(x,.224,z+s*m,6.1,.09,snow)
    }
    net(x,z,6.26,1.66)
  }
  slab(186.27,.154,293.84,11.72,24.51,'#4f877c')
  paintRect(186.27,.224,293.84,10.97,23.77,.12)
  for(const s of [-1,1]){
    slab(186.27+s*4.115,.224,293.84,.106,23.77,snow)
    slab(186.27,.224,293.84+s*6.4,8.23,.102,snow)
  }
  slab(186.27,.224,293.84,.108,12.8,snow)
  net(186.27,293.84,12.18,1.17)
  // Outdoor table tennis and calisthenics stations east of the gym.
  box(200,.062,164.13,41.82,.124,30.43,'#729987')
  box(199.2,.09,182.62,49,.18,5.12,sand)
  for(let i=0;i<8;i++){
    const x=182.85+i*4.96, z=176.08
    box(x,.934,z,1.525,.123,2.74,'#376da2')
    paintRect(x,1.043,z,1.48,2.67,.044)
    slab(x,1.043,z,.032,2.67,snow)
    box(x,1.074,z,1.83,.175,.04,'#173351')
    box(x,1.171,z,1.88,.037,.04,snow)
    for(const s of [-1,1]){
      box(x,.5,z+s*.82,1.03,.76,.17,'#a8b6b0')
      box(x,.184,z+s*.82,1.36,.123,.46,steel)
      for(const f of [-1,1])pole(x+s*.36,.12,168.7+f*.95,1.4,dark,.056)
      box(x+s*.36,1.54,168.7,.08,.08,2.6,'#f2c45f')
    }
    for (const f of [-1,1])pole(x+f*.86,.12,160.72,2.48,dark,.057)
    box(x,2.59,160.72,1.85,.094,.094,'#ebcb7d')
  }
  for(let i=0;i<6;i++){
    const x=190.23+3.6*i
    for(const s of [-1,1]){
      box(x+s*.44,2.7,152.14,.115,.118,3.86,'#e8c56e')
      for(const f of [-1,1])pole(x+s*.44,.12,152.14+f*1.87,2.57,dark,.065)
    }
    for(let j=-5;j<=5;j++)box(x,2.69,152.14+.35*j,.9,.077,.079,'#e8c56e')
  }

  group('gymCourt')
  // Two gymnasia with a thin metal standing-seam roof over paired clerestory bays.
  const facade='#e9dfd5',base='#c8bcb0',glass='#284455',roof='#e3ecf1',trim='#bcb9b4'
  const gz=168.08
  lamp(176,148.43)
  lamp(169.4,189.9)
  box(119,.032,170.9,111,.064,50,'#d4c5b8')
  box(199.72,.032,166.55,50.44,.064,41.3,'#d4c5b8')
  for(const x of [68.32,169.37]) {
    for(let i=-6;i<=6;i++)slab(x,.106,168+i*3.28,8.67,.066,'#b4a796')
    for(const s of [-1,1])slab(x+s*4.27,.106,168,.099,39.36,'#b4a796')
  }
  for(let i=0;i<13;i++)slab(113.66+i,.115,191.15,.068,8.53,'#b9ac9e')
  for(const [x,w,sign] of [[93.7,35.26,-1],[144.77,33.54,1]]){
    group(sign<0?'gym':'gymB');box(x,7.34,gz,w,14.68,36.3,facade)
    box(x,2.38,gz,w+.13,4.76,36.43,base)
    box(x,.25,gz,w+.28,.5,36.58,'#978c83')
    box(x,5.23,gz,w+.32,1.92,36.62,'#c7bfb6')
    box(x,6.2,gz,w+.55,.14,36.85,trim)
    box(x,13.98,gz,w+.42,.42,36.72,trim)
    box(x,14.64,gz,w+1.92,1.04,38.22,'#b6bfc8')
    box(x,15.21,gz,w+2.04,.18,38.34,roof)
    for(let j=-25;j<=25;j++)box(x+j*(w+1.26)/50,15.345,gz,.044,.094,38.25,'#c1ccd2')
    // A facade frame accepts local horizontal and normal coordinates.
    for(let face=0;face<4;face++){
      const side=face%2, f=face<2?1:-1
      const span=side?36.3:w, offset=side?w/2:18.15
      function panel(u,y,n,width,h,d,c){
        if(side)box(x+f*(offset+n),y,gz+u,d,h,width,c)
        else box(x+u,y,gz+f*(offset+n),width,h,d,c)
      }
      const inner=side && sign!==f
      if(inner){
        panel(0,6.92,.06,35.8,1.21,.21,'#273946')
        for(let j=-13;j<=13;j++)panel(j*1.31,6.92,.18,.055,1.21,.07,trim)
        continue
      }
      for(let j=0;j<8;j++){
        const u=(j-3.5)*span/8+(j%2===0?.52:-.52)
        panel(u,9.82,.064,2.37,6.88,.18,'#b5b3af')
        panel(u,9.82,.181,2.11,6.62,.092,glass)
        for(let k=-2;k<=2;k++)panel(u,9.79+k*1.11,.247,2.16,.09,.096,'#bfc4c3')
        panel(u,6.5,.28,2.45,.14,.42,facade)
        if(side && (j===3||j===4))continue
        panel(u,2.39,.119,2.38,2.69,.175,glass)
        panel(u,2.39,.231,.082,2.71,.088,trim)
        panel(u,2.79,.232,2.43,.094,.087,trim)
        panel(u,1.03,.27,2.56,.156,.45,facade)
      }
      if(side){
        panel(0,2.04,.14,7.87,3.89,.23,'#445d63')
        panel(0,4.1,.98,9.83,.46,2.51,'#c1b8af')
        panel(0,4.34,1,9.96,.116,2.6,'#e5dcd0')
        for(let j=-3;j<=3;j++)panel(j*1.273,2.1,.295,.119,3.8,.16,facade)
        panel(0,2.96,.29,7.87,.13,.17,facade)
        for(let j=0;j<3;j++)panel(0,.097+j*.147,1.5-j*.25,9-j*.3,.204+j*.03,3-j*.5,stone)
      }
      for(const s of [-1,1]){
        panel(s*(span/2-.21),7.34,.17,.122,14.62,.18,trim)
        for(let j=0;j<5;j++)panel(s*(span/2-.21),1.53+j*2.84,.252,.187,.125,.133,steel)
      }
    }
    // Low clipped hedges and planting beds.
    box(x+.51,.177,191.1,w-5.22,.354,5.32,'#9d946e')
    box(x+.51,.725,193.42,w-5.04,1.15,.81,'#70883a')
    for(const f of [-1,1])box(x+.51+f*(w-6.01)/2,.663,191.09,.83,1.09,4.81,'#6c893b')
  }
  // Elevated link with a small roof light well between the two volumes.
  group('gymLink');const bridgeX=119.66
  box(bridgeX,2.32,164.25,16.76,4.64,26.8,'#b8aea4')
  box(bridgeX,2.22,177.75,15.5,4.24,.18,glass)
  for(let i=-4;i<=4;i++)box(bridgeX+i*1.87,2.19,177.92,.135,4.38,.14,zinc)
  for(const f of [-1,1]){
    box(bridgeX+f*5.92,4.73,gz,4.9,2.16,35.82,stone)
    box(bridgeX+f*3.54,5.93,gz,.225,.34,15.2,trim)
    for(let i=-2;i<=2;i++)box(bridgeX+f*4.13,2.03,gz+8.2*i,.7,4.08,.7,stone)
    box(bridgeX,4.73,gz+f*12.75,6.98,2.16,10.32,stone)
    box(bridgeX,5.93,gz+f*7.54,7.28,.34,.215,trim)
    box(bridgeX,6.69,gz+f*17.79,16.6,.085,.09,steel)
    for(let i=-5;i<=5;i++)pole(bridgeX+i*1.57,5.8,gz+f*17.79,.89,steel,.037)
  }
  slab(bridgeX,4.7,gz,6.91,15.15,glass)
  for(let i=-4;i<=4;i++)box(bridgeX,4.86,gz+i*1.63,7.05,.12,.109,zinc)
  box(bridgeX,4.86,gz,.132,.13,15.21,zinc)
}
