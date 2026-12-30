// Original pixel drawings, in manifest order. Build-time only.
const fs=require('fs'), atlas=[];
const ink=0x151b31, shadow=0x29364a, slate=0x405563, light=0x63787b, cream=0xffda9e, rose=0xff8577, white=0xfff6dc, blue=0x429bff, ice=0x93faff;
for(const [s,a] of Object.entries(require('./animation_manifest.json').animations)){
fs.mkdirSync('assets/sprites/'+s,{recursive:true})
for(let f=0;f<a.target_frames;f++){
const toast=s==='birthday_drunk_21'
const i=toast?[0,1,2,3,4,5,6,5,6,7,7,7,7,8,9,10,11][f]:f
const b=Buffer.alloc(16384), has=(...names)=>names.includes(s), party=has('birthday_drunk_21'), walk=has('walk','run'), sleep=has('sleep'), roar=has('roar','atomic_breath'), charge=has('atomic_charge','atomic_breath'), joy=has('happy','birthday_celebration'), t=i*2*Math.PI/(toast?12:a.target_frames), wave=Math.sin(t)
function dot(x,y,c){x=Math.round(x);y=Math.round(y);if(x>=0&&x<64&&y>=0&&y<64)b.writeUInt32LE(0xff000000+c,4*(64*y+x))}
function box(x,y,w,h,c){for(let j=0;j<h;j++)for(let k=0;k<w;k++)dot(x+k,y+j,c)}
function oval(x,y,w,h,c){for(let j=-h;j<=h;j++)for(let k=-w;k<=w;k++)if(k*k*h*h+j*j*w*w<=w*w*h*h)dot(x+k,y+j,c)}
function ball(x,y,w,h,c){oval(x,y,w,h,ink);oval(x,y,w-1,h-1,c)}
function line(x,y,u,v,c){let n=Math.max(1,Math.abs(x-u),Math.abs(y-v));for(let k=0;k<=n;k++)dot(x+(u-x)*k/n,y+(v-y)*k/n,c)}
// Rounded volumes with stepped bands of light and a warm upper rim.
const mid=0x485c69, rim=0x91a09a, deep=0x1e293f, gold=0xe2a474
function form(cx,cy,w,h,colors=[deep,shadow,slate,mid,light,rim],tilt=0){
 for(let v=-h;v<=h;v++)for(let u=-w;u<=w;u++){
   const a=u/w,b=v/h,r=a*a+b*b
   if(r>1)continue
   const value=.46*Math.sqrt(1-r)-.47*b+.23*a
   const shade=r>.83&&b<-.4?5:value<-.3?0:value<0?1:value<.25?2:value<.52?3:4
   dot(cx+u,cy+v+u*tilt,colors[shade])
 }
}
const vanilla=[gold,0xecaf7d,0xf5c38f,0xffd39e,cream,0xffe5b8]
const run=has('run'), crouch=has('sit','land'), swing=walk?Math.round(4*wave):0
const drop=party?[0,0,0,0,-1,-2,-2,3,14,10,6,2][i]:sleep?21:crouch?10:has('sleep_enter')?7*i:has('wake')?21-7*i:0
const x=party?37+Math.round(3*wave):42+(run?2:has('look','curious')?Math.round(2*wave):0)
const y=(party?27:21)+drop+(walk?[0,1,-1,0,1,-1][i]:joy?-Math.abs(Math.round(3*wave)):Math.round(wave))
const body=Math.min(51,41+Math.round((y-21)*.47))
function crystal(x,y,r){
 for(let j=0;j<=r;j++){
  let half=Math.round(.7*j)
  for(let k=-half;k<=half;k++){
   let edge=half-Math.abs(k)
   dot(x+j,y+Math.round(.65*j)+k,edge==0?0x2559a4:edge==1?blue:edge==2||charge?ice:k<0?0xe4ffff:0x63c5ff)
  }
 }
}
// The tail curls upward and lags the hips on each step.
const lift=Math.round(2*Math.cos(t))
for(let k=0;k<=32;k++){
 let q=k/32
 const tx=8-17*q+39*q*q,ty=36+lift+(body-41)*q+44*q-32*q*q
 const r=2+Math.floor(8*q)
 oval(tx,ty,r,r,deep);oval(tx,ty-1,r-1,r-1,shadow)
 if(k>2)oval(tx,ty-2,r-2,r-2,slate)
}
for(const [u,v,r] of [[9,40,6],[10,32,9],[11,23,13],[15,14,14],[22,7,13],[31,3,11]])
 crystal(u+(x-42)*.55,v+Math.round((y-21)*(49-v)/50),r)
function paw(cx,cy,back){
 form(cx-1,cy-7,back?8:11,10)
 form(cx,cy-2,back?7:9,5)
 for(let k=0;k<3;k++){const u=cx+k*3;oval(u,cy+1,1,1,gold);box(u,cy,2,2,cream)}
}
const stride=walk?Math.round(5*wave):0
const up=walk?Math.round((run?6:4)*Math.cos(t)):0
if(!party||f<7||f>8)paw(48+stride,59-Math.max(0,up),true)
form(35,body,18,Math.min(19,61-body))
form(44,body-1,10,Math.min(17,60-body),vanilla,.1)
for(let k=-5;k<8;k+=5)line(39,body+k,49,body+k+1,0xeeb780)
form(53,body-5+swing,4,6,undefined,0.6)
if(!party||f<7||f>8)paw(30-stride,60-Math.max(0,-up),false)
for(const [u,v] of [[23,49],[27,47],[24,46],[20,40],[23,37]])box(u,v,2,1,light)
const open=roar||joy||party||has('surprised','eat_ram','drag','fall')
form(x-3,y+1,16,15,undefined,-.19)
form(x+7,y+6,11,8,vanilla,-.24)
form(x+8,y-1,11,7,undefined,-.18)
form(x-2,y,11,10,undefined,-.12)
if(open){
 const h=roar?8:party&&i==8?2:5
 oval(x+10,y+4,8,h+1,ink);oval(x+10,y+4,7,h,0x642c40)
 oval(x+11,y+4+Math.floor(h*.5),5,Math.ceil(h*.45),rose)
 box(x+5,y+4-Math.floor(h*.5),2,2,white);dot(x+15,y+2,white)
}else{
 line(x+2,y+4,x+8,y+4,ink);line(x+8,y+4,x+16,y+1,ink)
 dot(x+1,y+3,ink);dot(x+16,y+2,ink)
}
box(x+14,y-5,2,2,deep);dot(x+17,y-4,ink)
if(sleep||joy||party&&f!==8&&i>3&&i<11||has('blink')&&i==1){
 for(let j=-3;j<=3;j++)box(x-2+j,y-4+(sleep?1:-1)*Math.round(2-j*j/4),1,2,ink)
}else{
 oval(x-2,y-4,4,4,0x293342);oval(x-2,y-4,3,4,ink)
 box(x-4,y-6,2,2,white);dot(x,y-3,white);box(x-3,y-2,2,1,0x756157)
 if(has('angry','atomic_charge'))for(let j=0;j<2;j++)line(x-8,y-10+j,x+2,y-6+j,ink)
}
oval(x-8,y+2,4,2,0xd96462);oval(x-8,y+1,3,2,rose)
for(let j=-1;j<=1;j++)box(x-8+j*2,y+1,1,2,0xffb69b)
form(33+swing,body-4,7,5,undefined,.47)
box(38+swing,body,2,2,cream);dot(37+swing,body+2,cream)
if(party){
for(let j=0;j<14;j++){let w=Math.floor(j*.54);box(x-10+j*.45-w,y-22+j,2*w+1,1,ink);box(x-10+j*.45-w+1,y-22+j,2*w-1,1,j%6<3?rose:cream)}
ball(x-10,y-22,2,2,cream);line(x-10,y-8,x+4,y-8,white)
// Pitch forward, land chin first, then brace both paws and tuck the feet under.
if(i>=7&&i<=10){
 b.fill(0)
 const [hip,back,chin,tip,hand,hat]=[
  [24,44,37,33,45,34],
  [20,53,54,47,60,48],
  [21,52,48,51,59,43],
  [25,49,39,46,55,37]
 ][i-7]
 for(let j=0;j<=18;j++){
   const q=j/18, r=2+Math.floor(6*q)
   const xx=5-7*q+(hip+2)*q*q, yy=tip+(back+4-tip)*q+6*Math.sin(Math.PI*q)
   oval(xx,yy,r,r,deep);oval(xx,yy-1,r-1,r-1,slate)
 }
 for(let j=0;j<5;j++){
   let q=j/4
   crystal(7+20*q,Math.round((back-11)*(1-q)+(chin-16)*q)+Math.abs(j-2)*2,6+Math.min(j,4-j)*2)
 }
 form(hip+5,back,17,Math.min(14,62-back),undefined,i===7?-.28:0)
 form(hip+10,back+4,10,Math.min(10,58-back),vanilla)
 form(hip,54,9,8)
 form(hip-3,59,7,3)
 for(let j=0;j<3;j++)box(hip-4+j*3,60,2,2,cream)
 form(38,hand,8,Math.min(6,62-hand))
 for(let j=0;j<3;j++)box(39+j*2,hand+1,1,2,cream)
 const cx=i===10?36:39
 form(cx-2,chin-2,14,i===8?8:12,undefined,i===7?.4:0)
 form(cx+5,chin+3,9,Math.min(7,62-chin-3),vanilla)
 form(cx+5,chin-1,10,5,undefined,i===7?.35:0)
 box(cx+11,chin-3,2,1,deep)
 line(cx+2,chin+3,cx+12,chin+3,ink)
 if(i===9||i===10)oval(cx+6,chin+4,3,1,rose)
 if(i===10){oval(cx-2,chin-4,3,3,ink);box(cx-3,chin-6,2,2,white)}
 else {line(cx-6,chin-4,cx-3,chin-2,ink);line(cx-3,chin-2,cx,chin-4,ink)}
 oval(cx-7,chin+1,3,2,rose);box(cx-8,chin,2,1,cream)
 // A loose party hat tips forward on impact.
 const brim=chin-(i===8?9:12)
 for(let j=0;j<14;j++){
   let w=Math.floor(j*.6), center=hat+(cx-3-hat)*j/13
   box(center-w,brim-13+j,w*2+1,1,j%6<3?rose:white)
 }
 oval(hat,brim-14,2,2,cream)
 for(const [u,v] of [[13,25],[25,17],[51,24]]){
   if(i===8){box(u-2,v,5,1,white);box(u,v-2,1,5,white)}
   if(i===9||i===10){oval(u,v-(i-9)*6,2,2,white);oval(u,v-(i-9)*6,1,1,ink)}
 }
}
// Tangled ankles, a horizontal dive, then nose down with heels still in the air.
if(f===7||f===8){
 for(let d of [1,-1]){
  let x0=35+d*9, x1=35-d*(f===7?2:8)
  for(let j=0;j<=12;j++)oval(x0+(x1-x0)*j/12,45+j,6,5,deep)
  for(let j=0;j<=12;j++)oval(x0+(x1-x0)*j/12,45+j,5,4,d>0?shadow:mid)
  form(x1,58,8,4)
  for(let k=0;k<3;k++)box(x1+3*k,60,2,2,cream)
 }
 if(f===8){
  line(20,59,14,61,cream);line(20,56,15,53,cream)
  box(54,7,3,7,cream);box(54,16,3,2,cream)
 }
}
if(f>=10&&f<=12){
 b.fill(0)
 const [hx,hy,hip,heel,tip]=[[43,39,37,46,26],[42,51,34,18,14],[41,52,43,32,23]][f-10]
 // Tail whips up as the hindquarters pass over the planted muzzle.
 for(let j=0;j<=18;j++){
   const v=j/18
   oval(6+14*v,tip+(hip-tip)*v,2+6*v,2+6*v,shadow)
 }
 for(let j=0;j<4;j++)crystal(10+6*j,hip-15+(hy-hip)*j/5,9)
 form(24,hip,16,12,undefined,(hy-hip)/20)
 form(28,hip+7,11,5,vanilla,(hy-hip)/20)
 for(let d of [1,-1]){
   const toe=13+7*d, ty=heel+4*d
   for(let k=0;k<=10;k++)oval(20+(toe-20)*k/10,hip+(ty-hip)*k/10,5,5,slate)
   ball(toe,ty,6,5,shadow);oval(toe,ty,4,3,mid)
   for(let k=-1;k<=1;k++)oval(toe+3*k,ty-4,1,1,cream)
 }
 form(29,hip+4,6,5,undefined,.6)
 form(hx-3,hy-3,13,12,undefined,.45)
 form(hx-2,hy+5,8,5,vanilla,.1)
 form(hx+3,hy+3,7,7)
 box(hx+3,hy+8,3,2,ink)
 line(hx-3,hy-7,hx-2,hy-3,ink);line(hx-2,hy-3,hx-6,hy-4,ink)
 oval(hx-9,hy,3,2,rose)
 const hatX=f===10?35:48, hatY=hy-(f===11?34:25)
 for(let k=0;k<13;k++){
  let w=Math.floor(k*.55)
  box(hatX-w+(f===10?k*.6:-k*.25),hatY+k,2*w+1,1,k%6<3?rose:white)
 }
 oval(hatX,hatY,2,2,cream)
 if(f===10){line(45,14,52,26,white);line(49,13,54,22,cream)}
 else{
  for(let j=0;j<3;j++)line(30,60-j,19-j*2,60-j*5,cream)
  for(let u of [25,34,54]){box(u-2,24-u%9,5,1,white);box(u,22-u%9,1,5,white)}
 }
}
let m=f===7?39:f===8?41:f===9?37:f>=10&&f<=12?[28,40,51][f-10]:i>=8&&i<=10?55:Math.min(55,y+[19,15,10,7,6,7,10,20,17,17,17,19][i])
ball(50,m,5,5,cream);ball(50,m,3,3,slate);box(52,m-7,12,15,ink);box(53,m-6,10,13,white);box(54,m-4,8,10,0xec831e);box(55,m-3,5,7,0xffbf28);box(55,m-3,1,6,white)
for(let k=0;k<3;k++)oval(54+k*3,m-6,2,k==1?4:2,white)
if(f==6){box(60,y-6,1,9,ice);box(57,y-3,7,2,blue);box(59,y-4,3,4,ice);dot(60,y-2,white)}
}
// Trace the finished silhouette, keeping interior contours soft.
const mask=Buffer.from(b)
for(let k=0;k<4096;k++){
 if(mask[k*4+3])continue
 if([-64,64,-1,1].some(d=>Math.abs((k+d)%64-k%64)<=1&&mask[(k+d)*4+3]))dot(k%64,k>>6,ink)
}
if(has('eat_ram')){box(34,body-6,23,9,ink);box(35,body-5,21,7,0x51bc75);for(let j=36;j<55;j+=5){box(j,body-4,4,4,ink);box(j,body+1,4,2,cream)}}
if(has('birthday_exit')){for(let k=0;k<4096;k++)b.writeUInt32LE(0,k*4);for(let k=0;k<8;k++)ball(32+Math.cos(k*2)*i*7,36+Math.sin(k*2)*i*6,14-i*2,14-i*2,white)}
atlas.push(b);let png=require('child_process').execFileSync('convert',['-size','64x64','-depth','8','bgra:-','-strip','PNG32:-'],{input:b})
fs.writeFileSync('assets/sprites/'+s+'/'+String(f).padStart(2,'0')+'.png',png)
}}
const palette=[0], indices=Buffer.alloc(atlas.length*4096)
atlas.forEach((b,f)=>{
for(let i=0;i<4096;i++){
const color=b.readUInt32LE(i*4)
if(!palette.includes(color))palette.push(color)
if(palette.length>256)throw Error("Palette overflow")
indices[f*4096+i]=palette.indexOf(color)
}})
const table=Buffer.alloc(1024)
palette.forEach((v,i)=>table.writeUInt32LE(v,4*i))
fs.writeFileSync('assets/atlas.bin',Buffer.concat([table,indices]))
const png=fs.readFileSync('assets/sprites/idle/00.png')
const header=Buffer.from('00000100010040400000010020000000000016000000','hex')
header.writeUInt32LE(png.length,14)
fs.writeFileSync('assets/pet.ico',Buffer.concat([header,png]))
