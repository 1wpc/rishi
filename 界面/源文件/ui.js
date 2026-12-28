// 日蚀小屏界面，240×240，黑色 = 透明。每个画面都是时间的函数。
const UI=(()=>{
const P={ink:'#f5efe6',ice:'#6cc4ff',amber:'#ffab2e',green:'#4df08a',red:'#ff5449',violet:'#a77bff',gold:'#ffd79a',coral:'#ff8f6b',pink:'#ff6fa3'};
const cl=(x,a=0,b=1)=>Math.min(b,Math.max(a,x)),sm=(a,b,x)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)},TAU=Math.PI*2,br=(t,T)=>.5-.5*Math.cos(TAU*t/T);
const FONT='"Noto Sans SC","Source Han Sans SC","PingFang SC","Hiragino Sans GB","Microsoft YaHei",sans-serif';
// ---- 自绘数字：由圆弧和直线组成，等粗圆头，呼应圆环。单位：高 16，宽 10 ----
const G={0:'M0 5A5 5 0 0 1 10 5V11A5 5 0 0 1 0 11Z',1:'M2.6 2.8L6 0V16',2:'M.3 4.6A4.8 4.8 0 1 1 8.5 8L.4 16H10',3:'M.8 0H9.2L4.7 6.2A4.9 4.9 0 1 1 .3 12.6',4:'M7.6 16V0L0 11.4H10',5:'M9 0H2L1.2 7.1A5 5 0 1 1 .5 13.2',6:'M7.2 0L.95 8.1M0 11A5 5 0 1 0 10 11A5 5 0 1 0 0 11',7:'M0 0H10L3.6 16',8:'M1 3.9A4 3.9 0 1 0 9 3.9A4 3.9 0 1 0 1 3.9M.2 11.9A4.8 4.1 0 1 0 9.8 11.9A4.8 4.1 0 1 0 .2 11.9',9:'M2.8 16L9.05 7.9M0 5A5 5 0 1 0 10 5A5 5 0 1 0 0 5',':':'M1 5V5.01M1 11.5V11.51','%':'M0 3A3 3 0 1 0 6 3A3 3 0 1 0 0 3M6 13A3 3 0 1 0 12 13A3 3 0 1 0 6 13M10.6 .4L1.4 15.6'};
const PT={};const W={':':2,'%':12};
const num=(c,s,x,y,h,col,wt=1.35,al='c',a=1)=>{s=String(s);const k=h/16,gap=3.6,w=[...s].reduce((q,d)=>q+(W[d]||10)+gap,-gap)*k;let X=al==='c'?x-w/2-(s[0]==='1'?1.6*k:0):al==='r'?x-w:x;c.save();c.globalAlpha*=a;c.strokeStyle=col;c.lineCap=c.lineJoin='round';for(const d of s){c.save();c.translate(X,y-h/2);c.scale(k,k);c.lineWidth=d===':'?wt*1.5:wt;c.stroke(PT[d]||(PT[d]=new Path2D(G[d])));c.restore();X+=((W[d]||10)+gap)*k}c.restore();return w};
const txt=(c,s,x,y,size,col,a=1,al='center',w=500)=>{c.save();c.globalAlpha*=a;c.font=`${w} ${size}px ${FONT}`;c.textAlign=al;c.textBaseline='middle';c.fillStyle=col;if('letterSpacing'in c)c.letterSpacing=al==='center'?'2px':'1px';c.fillText(s,x+(al==='center'?1:0),y);c.restore()};
const line=(c,pts,col,w,a=1)=>{c.save();c.globalAlpha*=a;c.strokeStyle=col;c.lineWidth=w;c.lineCap=c.lineJoin='round';c.beginPath();pts.forEach((p,i)=>i?c.lineTo(...p):c.moveTo(...p));c.stroke();c.restore()};
const orb=(c,x,y,r,col,a=1)=>{c.save();c.globalAlpha*=a;const g=c.createRadialGradient(x,y,0,x,y,r*2.1);g.addColorStop(0,'#fff');g.addColorStop(.28,col);g.addColorStop(.48,col);g.addColorStop(.52,col+'55');g.addColorStop(1,col+'00');c.fillStyle=g;c.fillRect(x-r*2.1,y-r*2.1,r*4.2,r*4.2);c.restore()};
// 自绘数字 + 中文单位，整体居中
const unit=(c,n,u,y,col,a=1)=>{const h=21,g=9;n=String(n);const w=([...n].reduce((q,d)=>q+(W[d]||10)+3.6,-3.6))*h/16;c.save();c.font=`500 28px ${FONT}`;const v=c.measureText(u).width+(u.length-1);c.restore();const x=120-(w+g+v)/2;num(c,n,x,y,h,col,2,'l',a);txt(c,u,x+w+g,y,28,col,a,'left')};
// ---- 流体云：几颗融球，只亮边缘和高光，中间是空气，像一团悬着的液态玻璃 ----
const hex=h=>[1,3,5].map(i=>parseInt(h.slice(i,i+2),16));
const TINT={idle:['#fff1dc','#8fb4ff'],think:['#7fd0ff','#4a6bff'],act:['#8fdcff','#3f7dff'],ask:['#ffc35c','#ff7a1a'],done:['#fff6dc','#ffc45e'],err:['#ff7a6b','#c4162a'],sleep:['#a9b8e8','#4c5a9a'],pink:['#ffd3e0','#ff6fa3']};
let off,oc,im,last=0;
const cloud=(c,cx,cy,R,t,mode='idle',o={},N=112)=>{
 if(!off){off=document.createElement('canvas');oc=off.getContext('2d')}if(last!==N){off.width=off.height=N;im=oc.createImageData(N,N);last=N}
 let B=[],fl=1,gain=1,tint=TINT[mode]||TINT.idle;const s=Math.sin,q=Math.cos,sp=t*({think:2.2,act:2.6,done:1.6,sleep:.4}[mode]||.9);
 if(mode==='idle'){for(let i=0;i<4;i++)B.push([.25*s(t*.5+i*1.9),.22*q(t*.42+i*2.3),.36+.05*s(t*.6+i)]);if(o.poke!=null&&o.poke<1){const k=q(o.poke*11)*Math.exp(-o.poke*3.4)*.34;B=B.map(([x,y,r],i)=>[x*(1+k*2)+(i-1.5)*k*.35,y*(1-k),r]);tint=TINT.pink}}
 else if(mode==='think')for(let i=0;i<5;i++){const a=t*1.1+i*TAU/5;B.push([.42*q(a)*(1+.18*s(t*1.7)),.42*s(a)*(1-.18*s(t*1.7)),.23+.05*s(t*1.57+i*2.5)])}
 else if(mode==='act'){B.push([0,0,.4+.02*s(t*3)]);const n=o.n||1;for(let j=0;j<n;j++){const a=((t/2.4+j/n)*360-123.75)*Math.PI/180;for(let k=0;k<4;k++){const b=a-k*.24;B.push([.68*s(b),-.68*q(b),.17-.032*k])}}}
 else if(mode==='ask')B.push([0,0,.5+.1*br(t,1.6)]);
 else if(mode==='done'){const u=o.u??t,k=u<.3?sm(0,.3,u)*-.1:Math.exp(-(u-.3)*1.5)*sm(.3,.55,u)*.66;gain=1+Math.exp(-(((u-.4)/.2)**2))*.8;B.push([0,0,.3]);for(let i=0;i<8;i++){const a=i*TAU/8+u*.7;B.push([(.2+k)*q(a),(.2+k)*s(a),.2])}}
 else if(mode==='err')for(let i=0;i<6;i++){const a=i*TAU/6+.4,d=.56+.03*s(t*1.4+i*2);B.push([d*q(a)*(i%2?.8:1.05),d*s(a)*.86,.13+.05*(i%3)])}
 else if(mode==='sleep'){fl=2.3;gain=.5;for(let i=0;i<4;i++)B.push([(i-1.5)*.32,.03*s(t*.7+i),.3+.03*s(t*.8)])}
 const A=hex(tint[0]),Z=hex(tint[1]),d=im.data,e=2.6/N,lx=-.5,ly=-.75,wx=q(t*.5),wy=s(t*.5);let p=0;
 for(let j=0;j<N;j++){const y=(j+.5)*e-1.3;for(let i=0;i<N;i++,p+=4){const x=(i+.5)*e-1.3;let f=0,gx=0,gy=0;for(const b of B){const dx=x-b[0],dy=(y-b[1])*fl,D2=dx*dx+dy*dy+1e-4,v=b[2]*b[2]/D2;f+=v;gx+=v*dx/D2;gy+=v*dy/D2}
  let L=0,S=0,m=.5;if(f>.55){const g=Math.hypot(gx,gy)||1,nx=gx/g,ny=gy/g,h=f-1;m=.5+.5*(nx*wx+ny*wy);if(h>=0){const rim=Math.exp(-((h/.42)**2)),lit=.5+.5*(nx*lx+ny*ly)/.9;L=.07+rim*(.35+.75*lit)+.12*Math.max(0,ny)*Math.exp(-h*.5);const e1=x+.22*s(2.1*y+sp),e2=y+.22*s(2.4*x-sp*.8),w=s(3.1*e1+sp*.5)+s(3.6*e2-sp*.6+1.5*e1),v2=s(2.6*(e1-e2)+sp*.35);L+=(Math.max(0,1-Math.abs(w)*1.25)**2*.34+Math.max(0,1-Math.abs(w+v2*.9)*2.2)**2*.2)*Math.min(1,h*1.6);m=cl(m*.6+.2+.3*v2);S=Math.max(0,nx*lx+ny*ly)**10*Math.exp(-(((h-.75)/.4)**2))*1.0}else{L=.6*Math.exp(-((h/.045)**2))+.1*Math.exp(h*7)}}
  for(let k=0;k<3;k++)d[p+k]=Math.min(255,((Z[k]+(A[k]-Z[k])*m)*L+255*S)*gain);d[p+3]=255}}
 oc.putImageData(im,0,0);c.save();c.globalCompositeOperation='lighter';c.imageSmoothingEnabled=true;c.imageSmoothingQuality='high';c.drawImage(off,cx-R*1.3,cy-R*1.3,R*2.6,R*2.6);c.restore()};
// ---- 像素人----
let man=null;const setMan=i=>man=i;
const person=(c,t,row,fps)=>{if(!man)return;c.save();c.imageSmoothingEnabled=false;c.drawImage(man,Math.floor(t*fps)%24*48,row*48,48,48,12,8,216,216);c.restore()};
const pet=(c,t,mode,o={})=>{if(o.pet==='man'&&mode!=='sleep'&&mode!=='err')person(c,t,{idle:0,think:1,act:1,ask:2,done:3}[mode],{idle:8,think:5,act:8,ask:12,done:12}[mode]);else cloud(c,120,mode==='sleep'?176:118,mode==='sleep'?70:92,t,mode,o,o.N)};
// ---- 锦鲤 ----
const koi=(c,x,y,a,L,t,ca,cb)=>{c.save();c.translate(x,y);c.rotate(a);const w=u=>Math.sin(t*5-u*3.4)*L*.085*u*u*1.5,pt=u=>[-L*(u-.35),w(u)],R=u=>L*.155*Math.sqrt(Math.sin(Math.PI*Math.pow(cl(u+.03),.62)));const g=c.createLinearGradient(L*.35,0,-L*.9,0);g.addColorStop(0,ca);g.addColorStop(.55,cb);g.addColorStop(1,cb+'00');c.fillStyle=g;c.globalAlpha=.95;c.beginPath();for(let i=0;i<=16;i++){const u=i/16,q=pt(u);c.lineTo(q[0],q[1]-R(u))}for(let i=16;i>=0;i--){const u=i/16,q=pt(u);c.lineTo(q[0],q[1]+R(u))}c.fill();const e=pt(.96);c.globalAlpha=.55;for(const s of[-1,1]){const f=w(1.25);c.beginPath();c.moveTo(...e);c.quadraticCurveTo(e[0]-L*.2,e[1]+s*L*.05,e[0]-L*.42,f+s*L*.2);c.quadraticCurveTo(e[0]-L*.24,f*.6,e[0],e[1]);c.fill();c.beginPath();c.moveTo(L*.12,s*L*.1);c.quadraticCurveTo(0,s*L*.32,-L*.14,s*L*(.26+.04*Math.sin(t*3)));c.quadraticCurveTo(-L*.04,s*L*.14,L*.02,s*L*.1);c.fill()}c.restore()};
// ---- 全部画面 ----
const chip=(c,left,s,col,a=1)=>txt(c,s,left?16:224,200,30,col,a,left?'left':'right');
const S={
 home:(c,t,o)=>pet(c,t,'idle',o),think:(c,t,o)=>pet(c,t,'think',o),act:(c,t,o)=>pet(c,t,'act',o),
 quota:(c,t,{q=70,week,left='2:14',low}={})=>{week?txt(c,'本周',120,46,28,P.ink,.6):unit(c,'5','小时',46,P.ink,.6);const s=String(q),w=num(c,s,108,116,84,P.ink,1.3,'c',low?.55+.45*br(t,1.8):1);num(c,'%',108+w/2+13,146,24,P.ink,1.6,'l',.6);const a=week?'周一':left;if(week)txt(c,'周一重置',120,194,28,P.ink,.6);else unit(c,a,'重置',194,P.ink,.6)},
 focus:(c,t,{m=24,s=36,state='run'}={})=>{const run=state==='run';num(c,String(m).padStart(2,'0'),120,102,108,P.ink,1.15,'c',state==='pause'?.35+.25*br(t,3):1);if(run)num(c,String(s).padStart(2,'0'),120,192,26,P.coral,1.8);else txt(c,state==='pause'?'暂停':'红键开始',120,192,28,P.coral)},
 fish:(c,t,{feed}={})=>{c.save();c.globalCompositeOperation='lighter';for(let i=0;i<5;i++){const x=[22,40,196,212,226][i],h=[70,44,58,92,40][i],p=[];for(let k=0;k<=8;k++)p.push([Math.min(228,Math.max(12,x+Math.sin(t*.8+i+k*.5)*k*.9)),226-h*k/8]);line(c,p,'#2fae8c',3,.42)}
  for(let i=0;i<6;i++){const u=(t*.11+i/6)%1,x=60+i*24+Math.sin(t+i)*5;c.globalAlpha=.4*Math.sin(u*Math.PI);c.strokeStyle='#bfe9ff';c.lineWidth=2;c.beginPath();c.arc(x,222-u*200,3+i%3,0,7);c.stroke()}c.globalAlpha=1;
  const F=[['#fff4e6','#ff5a36',74,0],['#ffe9c9','#ffc67a',58,2.2],['#e9f6ff','#6cc4ff',48,4.3]],k=feed==null?0:sm(0,.5,feed)*(1-sm(1.8,3,feed));F.forEach(([a,b,L,p],i)=>{const f=q=>{const w=q*(.42+i*.03)+p;return[(120+54*Math.sin(w))*(1-k)+(120+(i-1)*40)*k,(112+(i-1)*46+14*Math.sin(w*1.7+i))*(1-k)+(66+i*16)*k]},A=f(t),Z=f(t+.05);koi(c,...A,k>.6?-1.2+i*-.35:Math.atan2(Z[1]-A[1],Z[0]-A[0]),L,t+i,a,b)});
  if(feed!=null&&feed<2)for(let i=0;i<5;i++){const y=14+feed*26+i*3;orb(c,96+i*12,y,2.2,P.gold,1-sm(1.1,2,feed))}c.restore()},
 chase:(c,t,{n=0}={})=>{if(n){txt(c,'连中',120,48,28,P.ink,.6);num(c,n,120,126,96,P.ink,1.25)}else{const x=120;orb(c,x,96,15+3*br(t,1.2),P.pink);txt(c,'碰到就按',120,176,36,P.ink)}},
 ask:(c,t,{verb='改文件',on='app.js',danger,wait=1,hold=0,no=0}={})=>{const b=danger?Math.max(Math.exp(-(((t%1.5/1.5-.12)/.07)**2)),.8*Math.exp(-(((t%1.5/1.5-.36)/.08)**2))):br(t,1.6),n=Math.min(3,wait);for(let i=0;i<n;i++)orb(c,120+(i-(n-1)/2)*30,40,i?5:8.5+3*b,P.amber,i?.55:.75+.25*b);
  txt(c,verb,120,96,54,P.ink);txt(c,on,120,146,28,danger?P.amber:P.ink,danger?1:.6);chip(c,1,'拒绝',P.red);chip(c,0,danger?'按住':'同意',P.green);
  if(danger||hold)line(c,[[164,224],[224,224]],P.green,3,.3);if(hold)line(c,[[224,224],[224-208*hold,224]],P.green,5);if(no)line(c,[[16,224],[16+208*no,224]],P.red,5)},
 ok:(c,t)=>{const k=sm(.05,.4,t),p=[[72,124],[106,158],[170,88]],a=[p[0]];const u=k*139;if(u<48)a.push([72+34*u/48,124+34*u/48]);else a.push(p[1],[106+64*(u-48)/91,158-70*(u-48)/91]);line(c,a,P.green,11,1-sm(.7,.95,t))},
 no:(c,t)=>{const k=sm(.05,.22,t),j=sm(.18,.36,t),a=1-sm(.65,.88,t),x=Math.sin(t*38)*5*Math.exp(-t*9);line(c,[[84+x,84],[84+72*k+x,84+72*k]],P.red,11,a);if(j)line(c,[[156+x,84],[156-72*j+x,84+72*j]],P.red,11,a)},
 stop:(c,t)=>{const w=t<.12?1:1-sm(.12,.42,t);if(t<.5)line(c,[[120-104*w,118],[120+104*w,118]],t<.12?'#ffffff':P.red,t<.12?9:4,1);if(t>.5)txt(c,'已停',120,118,48,P.ink,sm(.5,.75,t))},
 talk:(c,t)=>{for(let i=0;i<7;i++){const d=Math.abs(i-3),h=16+54*(.5+.5*Math.sin(TAU*(t*1.05-d/8)*1+0))*(1-d*.17);line(c,[[120+(i-3)*25,98-h/2],[120+(i-3)*25,98+h/2]],P.violet,9,1-d*.13)}txt(c,'松开发送',120,192,28,P.ink,.6)},
 done:(c,t,o={})=>{const a=sm(.75,1.15,t);c.save();c.globalAlpha=1;if(o.pet==='man')person(c,t,3,12);else cloud(c,120,118-34*a,92-40*a,t,'done',{u:t},o.N);c.restore();if(o.pet!=='man'){txt(c,o.big?'大功告成':'完成',120,164,o.big?46:50,P.ink,a);if(o.min){unit(c,o.min,'分钟',210,P.ink,a*.6)}}},
 error:(c,t,o={})=>{cloud(c,120,76,64,t,'err',{},o.N);txt(c,'出错了',120,162,46,P.ink);txt(c,'看电脑',120,206,28,P.red)},
 off:(c,t)=>{const d=26+10*br(t,2.4);for(const s of[-1,1]){c.save();c.strokeStyle=P.ink;c.globalAlpha=.55;c.lineWidth=4;c.beginPath();c.arc(120+s*d,96,15,0,7);c.stroke();c.restore()}txt(c,'未连接',120,170,34,P.ink,.7)},
 night:(c,t,{clock='23:48'}={})=>{num(c,clock,120,96,58,P.ink,1.3,'c',.34);pet(c,t,'sleep',{N:80})},
 boot:(c,t)=>{const k=sm(.2,1.7,t),x=120+(1-k)*150,y=98-(1-k)*26,a=sm(0,.4,t);c.save();c.globalAlpha=a;const g=c.createRadialGradient(120,98,50,120,98,88);g.addColorStop(0,'#fff3d8');g.addColorStop(.2,'#ffcf86');g.addColorStop(.45,'#ff9a4a55');g.addColorStop(1,'#ff9a4a00');c.fillStyle=g;c.beginPath();c.arc(120,98,88,0,7);c.fill();c.globalAlpha=1;c.fillStyle='#000';c.beginPath();c.arc(x,y,55,0,7);c.fill();c.restore();const f=Math.exp(-(((t-1.75)/.22)**2));if(f>.02)orb(c,120+39,98-39,13*f+.1,P.gold,f);txt(c,'日蚀',120,204,34,P.ink,sm(1.9,2.5,t))}
};
// ---- 根据设备状态选画面 ----
const REQ=[[['改文件','app.js'],['跑测试','npm test'],['建文件','ui.css']],[['删文件','先看电脑'],['推代码','先看电脑'],['装软件','先看电脑']]];
class View{
 constructor(){this.key='';this.t0=0;this.toast=null;this.fx=null;this.pet='cloud';this.feed=-9;this.poke=-9;this.rn=0;this.bootAt=null;this.cv=document.createElement('canvas');this.cv.width=this.cv.height=240;this.c=this.cv.getContext('2d');this.pv=document.createElement('canvas');this.pv.width=this.pv.height=240}
 pick(D,now){
  const f=D.fxs;if(f&&f!==this.fx){this.fx=f;const d={ok:.95,no:.9,stop:1.6,done:3,big:5}[f.n];if(d)this.toast={n:f.n,t:f.t,d};else if(/^tap|poke|feed|start|arrive/.test(f.n))this.toast=null;if(f.n==='feed')this.feed=f.t;if(f.n==='poke')this.poke=f.t}
  const o={pet:this.pet},H=k=>D.held[k]&&!D.held[k].used&&D.held[k].t-D.askAt>=.8?cl(now-D.held[k].t):0;
  if(this.bootAt!=null){if(now-this.bootAt<3.4)return['boot',{},this.bootAt];this.bootAt=null}
  if(D.off)return['off',{}];if(D.night){const n=new Date();return['night',{clock:String(n.getHours()).padStart(2,'0')+':'+String(n.getMinutes()).padStart(2,'0')}]}
  if(D.ask){if(!D.ask.meta)D.ask.meta=REQ[D.ask.danger?1:0][this.rn++%3];const n=H('L');return['ask',{verb:D.ask.meta[0],on:D.ask.meta[1],danger:D.ask.danger,wait:D.ask.wait||1,hold:D.ask.danger?H('R'):0,no:n>.3?n:0},null,D.ask]}
  if(D.err)return['error',o];if(D.talk)return['talk',{}];
  const T=this.toast;if(T){if(now-T.t<T.d)return[T.n==='big'?'done':T.n,{...o,big:T.n==='big',min:T.n==='big'?'26':'3'},T.t];this.toast=null}
  const g=['pet','quota','focus','fish','chase'][D.page];
  if(g==='quota')return['quota',D.week?{q:Math.round(D.w*100),week:true}:{q:Math.round(D.q*100),low:D.q<.2}];
  if(g==='focus'){const r=Math.max(0,1500*(1-(D.run?D.f:0)));return['focus',D.run?{m:Math.floor(r/60),s:Math.floor(r%60),state:D.pause?'pause':'run'}:{m:25,state:'ready'}]}
  if(g==='fish')return['fish',{feed:now-this.feed<3?now-this.feed:null}];if(g==='chase')return['chase',{n:D.ch.score}];
  if(D.parked)return['home',{...o,park:1}];
  return[D.ai||'home',{...o,n:D.n,poke:now-this.poke}]}
 render(D,now){const[k,o,t0,id]=this.pick(D,now),key=k==='think'||k==='act'?k:k+(id?this.rn:'');if(key!==this.key||this.id!==id){const p=this.pv.getContext('2d');p.drawImage(this.cv,0,0);this.key=key;this.id=id;this.t0=now}
  const c=this.c,a=sm(0,.24,now-this.t0),z=.93+.07*a;c.setTransform(1,0,0,1,0,0);c.globalAlpha=1;c.globalCompositeOperation='source-over';c.fillStyle='#000';c.fillRect(0,0,240,240);
  c.save();c.translate(120,120);c.scale(z,z);c.translate(-120,-120);S[k](c,t0!=null?now-t0:now,o);if(o.park){c.globalCompositeOperation='source-over';orb(c,120,26,6+2*br(now,2.2),P.amber)}c.restore();
  if(a<1){c.save();c.globalCompositeOperation='source-over';c.globalAlpha=1-a;c.drawImage(this.pv,0,0);c.restore()}return this.cv}
}
return{S,P,View,setMan,num};
})();
