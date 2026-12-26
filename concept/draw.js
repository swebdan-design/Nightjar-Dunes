// Drawing at DS size: greys first, then Nightjar's ink pass turns them to two colours.
const $ = i => document.getElementById(i), rgb = (r, g, b) => (255 << 24 | (b & 252) << 16 | (g & 252) << 8 | r & 252) >>> 0
const X=256,Y=192,FL=205,buf=new Uint32Array(X*Y),zb=new Float32Array(X*Y),tctx=$('top').getContext('2d'),bctx=$('bot').getContext('2d')
const im=tctx.createImageData(X,Y),bim=bctx.createImageData(X,Y),bb=new Uint32Array(bim.data.buffer),tb=new Uint32Array(im.data.buffer)
const RIP=new Uint8Array(4096);for(let z=0;z<64;z++)for(let x=0;x<64;x++){const p=fr((x*10+z*3)/64+.35*sin(z*PI/16)+.12*sin(x*PI/8));RIP[z*64+x]=p<.25?1:p<.5?2:0}
const BAYER=[0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5]
// ink and paper pairs, from Nightjar's DS build (5 bits a channel)
const TINTS=[['Paper',[3,3,3],[28,27,25]],['Amber',[4,1,1],[31,19,9]],['Frost',[1,2,7],[22,28,31]],['Moss',[1,4,3],[20,30,22]],['Reverse',[28,27,25],[3,3,3]]]
let tm=0,IK,PP;const g3=v=>[v,v,v]
const R=[...Array(64)].map((_,i)=>{const s=[20,82,136,186,226,250],p=i/63*4.999,k=floor(p);return g3(mix(s[k],s[k+1],p-k))}),SK=[g3(4),g3(80),g3(224),g3(255)]
function setTime(){const t=TINTS[tm],c=a=>rgb(...a.map(v=>v*8.226));$('tint').textContent=t[0];IK=c(t[1]);PP=c(t[2])}
setTime()
const ib=new Uint8Array(X*Y);let pid=0
// Nightjar's ink pass: greys snap to six 4x4 patterns, part edges and dune crests become lines
function ink(){for(let y=0;y<Y;y++)for(let x=0;x<X;x++){const i=y*X+x,l=buf[i]&255,d=ib[i];let v
  if(d)v=l>200||l>100&&BAYER[(y&3)*4+(x&3)]<8;else if(l>236)v=1;else{const k=l<34?0:l<70?2:l<112?4:l<150?8:l<190?12:14;v=BAYER[(y&3)*4+(x&3)]<k}
  if(x&&y&&x<X-1&&y<Y-1){const w=zb[i];if(d){for(const j of[i-1,i+1,i-X,i+X])if(ib[j]&&ib[j]!=d&&w>zb[j]*1.045){v=1;break}}
   else if(ib[i-1]||ib[i+1]||ib[i-X]||ib[i+X])v=1
   else if(zb[i-X]<w*.8&&w>.0085)v=0}
  tb[i]=v?PP:IK}}
const MUL=[1,.8,1,1.35,.55,.3,.08]
let cam,tris
function tocam(x,y,z){const dx=x-cam.x,dy=y-cam.y,dz=z-cam.z,q=dx*cam.s+dz*cam.c;return[dx*cam.c-dz*cam.s,dy*cam.cp+q*cam.sp,q*cam.cp-dy*cam.sp]}
// vertex: [cx,cy,cz,u,v,shade]; col null = sand
function poly(p,col,al=1,bias=1){const o=[];for(let i=0;i<p.length;i++){const a=p[i],b=p[(i+1)%p.length];if(a[2]>.4)o.push(a);if(a[2]>.4!=b[2]>.4){const t=(.4-a[2])/(b[2]-a[2]);o.push(a.map((v,k)=>mix(v,b[k],t)))}}
 for(let i=2;i<o.length;i++)tri(o[0],o[i-1],o[i],col,al,bias)}
function tri(a,b,c,col,al,bias){
 const P=v=>{const w=1/v[2];return[128+FL*v[0]*w,96-FL*v[1]*w,w,v[3]*w,v[4]*w,v[5]*w]};a=P(a);b=P(b);c=P(c)
 let A=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]);if(abs(A)<1e-6)return
 const x0=max(0,Math.ceil(min(a[0],b[0],c[0])-.5)),x1=min(X-1,floor(max(a[0],b[0],c[0])-.5)),y0=max(0,Math.ceil(min(a[1],b[1],c[1])-.5)),y1=min(Y-1,floor(max(a[1],b[1],c[1])-.5))
 if(max(a[0],b[0],c[0])<0||min(a[0],b[0],c[0])>X||max(a[1],b[1],c[1])<0||min(a[1],b[1],c[1])>Y)return;tris++
 A=1/A;const fg=SK[2]
 for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++){const px=x+.5,py=y+.5
  const wb=((px-a[0])*(c[1]-a[1])-(py-a[1])*(c[0]-a[0]))*A,wc=((b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]))*A,wa=1-wb-wc
  if(wa<-1e-7||wb<-1e-7||wc<-1e-7)continue
  const w=wa*a[2]+wb*b[2]+wc*c[2],i=y*X+x;if(w*bias<=zb[i])continue
  const z=1/w;let r,g,bl
  if(col){r=col[0];g=col[1];bl=col[2]}else{
   const u=(wa*a[3]+wb*b[3]+wc*c[3])*z,v=(wa*a[4]+wb*b[4]+wc*c[4])*z,s=(wa*a[5]+wb*b[5]+wc*c[5])*z
   let m=0;if(z<34){const X4=floor(u*4),Z4=floor(v*4),t=G[(Z4&2047)*N+(X4&2047)]
     m=t?3+t:G[(Z4+1&2047)*N+(X4+1&2047)]?3:z<17?RIP[(Z4&63)*64+(X4&63)]:0}
   else{const t=F[(floor(v)&511)*W+(floor(u)&511)];m=t?3+t:0}
   const q=R[clamp(s*63|0,0,63)],k=MUL[m];r=min(255,q[0]*k);g=min(255,q[1]*k);bl=g}
  const f=clamp((z-40)/75,0,1);if(f>0){r=mix(r,fg[0],f);g=mix(g,fg[1],f);bl=mix(bl,fg[2],f)}
  if(al<1){const d=buf[i];r=mix(d&255,r,al);g=mix(d>>8&255,g,al);bl=mix(d>>16&255,bl,al)}else{zb[i]=w;ib[i]=pid}
  buf[i]=rgb(r,g,bl)}}
function sky(){const hy=96-FL*cam.sp/cam.cp,[a,b,c,d]=SK
 for(let y=0;y<Y;y++){let t=clamp(floor((y-hy+110)/6)*6/110,0,1);const q=t<.55?a.map((v,i)=>mix(v,b[i],t/.55)):b.map((v,i)=>mix(v,c[i],(t-.55)/.45));buf.fill(rgb(...q),y*X,y*X+X)}
 const sa=an(atan2(S[0],S[2])-cam.a),sx=128+FL*sa,sy=hy-38
 for(let i=0;i<70;i++){const x=floor(128+FL*an(i*2.399-cam.a)),y=floor(hy-44-(i*37%80));if(x>=0&&x<X&&y>=0)buf[y*X+x]=0xffffffff}
 for(let y=-19;y<=19;y++)for(let x=-19;x<=19;x++)if(x*x+y*y<350){const u=floor(sx+x),v=floor(sy+y);if(u>=0&&u<X&&v>=0&&v<Y)buf[v*X+u]=rgb(...d)}
 for(const[k,A,B]of[[.3,g3(125),g3(125)],[.7,g3(172),g3(172)]]){const q=rgb(...A.map((v,i)=>mix(v,B[i],k)*(k<.5?.94:.96)))
  for(let x=0;x<X;x++){const t=cam.a+(x-128)/FL,h=k<.5?9+6*abs(sin(t*3))+3*sin(t*7+1):4+5*abs(sin(t*4+1));for(let y=max(0,floor(hy-h));y<Y;y++)buf[y*X+x]=q}}
 zb.fill(0);ib.fill(0);pid=0}
// nearest cells first, stopping before the frame would pass what a DS can draw
function land(){const cx=floor(cam.x/4),cz=floor(cam.z/4),L=[]
 for(let j=-35;j<=35;j++)for(let i=-35;i<=35;i++){const wx=(cx+i)*4,wz=(cz+j)*4,dx=wx+2-cam.x,dz=wz+2-cam.z,f=dx*cam.s+dz*cam.c,l=abs(dx*cam.c-dz*cam.s);if(f<-3||f>116||l>f*.63+6)continue;L.push([f,i,j,wx,wz])}
 L.sort((a,b)=>a[0]-b[0]);for(const[f,i,j,wx,wz]of L){if(tris>1990-2*(dust.length+clods.length))break
  const q=[0,1,2,3].map(n=>{const a=n&1,b=n>>1,k=id(cx+i+a,cz+j+b),x=wx+a*4,z=wz+b*4;return[...tocam(x,H[k],z),x,z,V[k]]});poly([q[0],q[1],q[2]]);poly([q[1],q[3],q[2]])}}
// place a model: B is its position and three axes
let B;const loc=(x,y,z)=>[B.p[0]+B.r[0]*x+B.u[0]*y+B.f[0]*z,B.p[1]+B.r[1]*x+B.u[1]*y+B.f[1]*z,B.p[2]+B.r[2]*x+B.u[2]*y+B.f[2]*z]
const TONE=[...Array(256)].map((_,i)=>g3(i))
function show(F,off=0,sc=1){for(const f of F){pid=f[1]+off;const p=[];let far=1;for(let i=2;i<f.length;i++){const v=tocam(...loc(f[i][0]*sc,f[i][1]*sc,f[i][2]*sc));if(v[2]>.4)far=0;p.push([...v,0,0,0])}if(!far)poly(p,TONE[f[0]])}pid=0}
function axes(p,up,h,flip=0,roll=0){const l=hypot(...up),U=up.map(v=>v/l);let f=[sin(h),0,cos(h)];const d=f[0]*U[0]+f[2]*U[2];f=f.map((v,i)=>v-U[i]*d);const m=hypot(...f);f=f.map(v=>v/m);let u=U,r=[U[1]*f[2]-U[2]*f[1],U[2]*f[0]-U[0]*f[2],U[0]*f[1]-U[1]*f[0]]
 const turn=(a,b,t)=>[a.map((v,i)=>v*cos(t)+b[i]*sin(t)),b.map((v,i)=>v*cos(t)-a[i]*sin(t))];if(flip)[f,u]=turn(f,u,flip);if(roll)[r,u]=turn(r,u,roll);return{p,u,f,r}}
function shadow(x,y,z,w,l,h){const g=ground(x,z),e=min(1,3/(1+max(0,y-g)*.25)),c=cos(h),s=sin(h),k=max(0,y-g),q=[[-w,-l],[w,-l],[w,l],[-w,l]].map(([a,b])=>{const X_=x+(a*c+b*s)*e-S[0]*min(k,14)*.7,Z_=z+(b*c-a*s)*e-S[2]*min(k,14)*.7;return[...tocam(X_,ground(X_,Z_)+.07,Z_),0,0,0]});poly(q,g3(0),.72,1.06)}
const dust=[]
const puff=(x,y,z,k=1)=>{if(dust.length<56)dust.push({x,y,z,k,t:0,q:Math.random()})}
// clods: small, fast, and they fall
const clods=[]
function spray(x,y,z,vx,vy,vz){if(clods.length<110)clods.push({x,y,z,vx:vx+(Math.random()-.5)*2.4,vy:vy*(.55+Math.random()*.7),vz:vz+(Math.random()-.5)*2.4,t:0,k:Math.random()})}
function clodsDraw(dt){for(let i=clods.length;i--;){const d=clods[i];d.t+=dt;d.vy-=13*dt;d.x+=d.vx*dt;d.y+=d.vy*dt;d.z+=d.vz*dt;if(d.t>1.3||d.vy<0&&d.y<terrain(d.x,d.z)){clods.splice(i,1);continue}
  const q=tocam(d.x,d.y,d.z);if(q[2]<1)continue;const n=q[2]<9?d.k<.5?3:2:q[2]<22?2:1,sx=floor(128+FL*q[0]/q[2]),sy=floor(96-FL*q[1]/q[2]),w=1/q[2],v=d.k<.55?0xffffffff:rgb(0,0,0);tris+=2;for(let y=sy;y<sy+n;y++)for(let x=sx;x<sx+n;x++)if(x>=0&&x<X&&y>=0&&y<Y&&w>zb[y*X+x]*.98){buf[y*X+x]=v;ib[y*X+x]=0}}}
function puffs(dt){clodsDraw(dt);for(let i=dust.length;i--;){const d=dust[i];d.t+=dt*1.3;d.y+=dt*1.1*d.k;d.x+=dt*(d.q-.5)*3*d.k;d.z+=dt*(fr(d.q*7)-.5)*3*d.k;if(d.t>1){dust.splice(i,1);continue}
  const p=tocam(d.x,d.y,d.z);if(p[2]<1.5)continue;const r=(.12+d.t*.6)*d.k*FL/p[2],sx=128+FL*p[0]/p[2],sy=96-FL*p[1]/p[2],w=1/p[2],al=.75*(1-d.t);tris+=2
  for(let y=max(0,floor(sy-r));y<min(Y,sy+r);y++)for(let x=max(0,floor(sx-r));x<min(X,sx+r);x++){const k=y*X+x;if((x-sx)**2+(y-sy)**2<r*r&&w>zb[k]*.98){const o=buf[k]&255,v=mix(o,255,al);buf[k]=rgb(v,v,v)}}}}
// ---- flat drawing, on either screen
let tgt=bb
const FONT=[0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,8,8,62,8,8,0,0,0,0,0,8,8,8,8,8,0,96,96,0,0,32,16,8,4,2,62,81,73,69,62,0,66,127,64,0,66,97,81,73,70,33,65,69,75,49,24,20,18,127,16,39,69,69,69,57,60,74,73,73,48,1,113,9,5,3,54,73,73,73,54,6,73,73,41,30,0,54,54,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,126,17,17,17,126,127,73,73,73,54,62,65,65,65,34,127,65,65,34,28,127,73,73,73,65,127,9,9,9,1,62,65,73,73,122,127,8,8,8,127,0,65,127,65,0,32,64,65,63,1,127,8,20,34,65,127,64,64,64,64,127,2,12,2,127,127,4,8,16,127,62,65,65,65,62,127,9,9,9,6,62,65,81,33,94,127,9,25,41,70,70,73,73,73,49,1,1,127,1,1,63,64,64,64,63,31,32,64,32,31,63,64,56,64,63,99,20,8,20,99,7,8,112,8,7,97,81,73,69,67,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0]   // 5 x 7 columns, from Nightjar
const box=(x,y,w,h,c)=>{for(let j=max(0,y);j<min(Y,y+h);j++)for(let i=max(0,x);i<min(X,x+w);i++)tgt[j*X+i]=c}
function text(s,x,y,c,k=1){for(const ch of String(s).toUpperCase()){const o=(ch.charCodeAt(0)-32)*5;for(let a=0;a<5;a++)for(let b=0;b<7;b++)if(FONT[o+a]>>b&1)box(x+a*k,y+b*k,k,k,c);x+=6*k}}
// Nightjar's panel: a solid line with stepped corners and a dotted line inside
function panel(x,y,w,h){box(x+3,y,w-6,1,PP);box(x+3,y+h-1,w-6,1,PP);box(x,y+3,1,h-6,PP);box(x+w-1,y+3,1,h-6,PP);for(const[a,b]of[[x+1,y+1],[x+w-3,y+1],[x+1,y+h-3],[x+w-3,y+h-3]])box(a,b,2,2,PP)
 for(let i=5;i<w-4;i+=2){box(x+i,y+3,1,1,PP);box(x+i,y+h-4,1,1,PP)}for(let j=5;j<h-4;j+=2){box(x+3,y+j,1,1,PP);box(x+w-4,y+j,1,1,PP)}}