import {campus} from './campus.js'
import fs from 'node:fs'
let dir='work/mesh/';fs.mkdirSync(dir,{recursive:true})
let vertices=0,faces=0
for(const [id,b] of Object.entries(campus())){
 let v=new Float32Array(b.p.length*2)
 for(let j=0;j<b.p.length;j+=3)for(let n=0;n<3;n++){v[j*2+n]=b.p[j+n];v[j*2+3+n]=b.c[j+n]}
 if(v.some(x=>!Number.isFinite(x)))throw Error(id)
 fs.writeFileSync(dir+id+'.v',v);fs.writeFileSync(dir+id+'.i',b.i)
 console.log(id,b.p.length/3,b.i.length/3);vertices+=b.p.length/3;faces+=b.i.length/3
}console.log('Total',vertices,faces)
