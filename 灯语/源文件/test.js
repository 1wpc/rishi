const L=require('./lamp.js'),lum=c=>.21*c[0]+.72*c[1]+.07*c[2];let bad=0;const ok=(n,x)=>{console.log((x?'通过 ':'失败 ')+n);if(!x)bad++};
// 1 所有效果在全程都是合法数值
let nan=0,mxv=0;const chk=f=>f.forEach(c=>c.forEach(v=>{if(!isFinite(v)||v<0)nan++;mxv=Math.max(mxv,v)}));
for(const n in L.loop)for(let t=0;t<12;t+=.03)chk(L.loop[n](t,{pos:3,gap:7,dir:1}));for(const n in L.fx)for(let t=0;t<L.fx[n][0];t+=.01)chk(L.fx[n][1](t,L.loop.quota(t,{}),{}));
ok('数值合法，最大 '+mxv.toFixed(2),!nan&&mxv<1.7);
// 2 闪烁：整体亮度大幅起落每秒不超过 3 次
const flash=(f,d)=>{let v=[],worst=0;for(let t=0;t<d;t+=.01)v.push(f(t).reduce((a,c)=>a+Math.max(...c),0)/12);let ext=[],hi=v[0],lo=v[0],dir=0;v.forEach((x,i)=>{if(dir>=0){hi=Math.max(hi,x);if(x<hi-.2){ext.push(i);dir=-1;lo=x}}if(dir<=0){lo=Math.min(lo,x);if(x>lo+.2){dir=1;hi=x}}});ext.forEach(a=>worst=Math.max(worst,ext.filter(b=>b>=a&&b<a+100).length));return worst};
let w=0;for(const n in L.loop)w=Math.max(w,flash(t=>L.loop[n](t,{pos:3,gap:7,n:3}),10));for(const n in L.fx)w=Math.max(w,flash(t=>L.fx[n][1](t,L.loop.quota(t,{}),{}),L.fx[n][0]));ok('每秒最多闪 '+w+' 次（上限 3）',w<=3);
// 3 只看灰度（色盲、照片）也能分清：比较亮度随时间和位置的图案，允许错开起始时间
const T=48,dt=.1,pat=f=>Array.from({length:T},(_,k)=>f(k*dt).map(c=>Math.max(...c)));const S={额度:t=>L.loop.quota(t,{}),思考:t=>L.loop.think(t),动手:t=>L.loop.act(t,{}),权限:t=>L.loop.ask(t),危险:t=>L.loop.danger(t,{}),出错:t=>L.loop.error(t),说话:t=>L.loop.talk(t),稍后:t=>L.parked(L.loop.quota(t,{}),t)};
const k=Object.keys(S);let min=[9];for(let a=0;a<k.length;a++)for(let b=a+1;b<k.length;b++){const A=pat(S[k[a]]);let m=9;for(let o=0;o<4;o+=.2){const B=pat(t=>S[k[b]](t+o));let s=0;A.forEach((r,i)=>r.forEach((x,j)=>s+=Math.abs(x-B[i][j])));m=Math.min(m,s/T/12)}if(m<min[0])min=[m,k[a],k[b]]}
ok(`去掉颜色后最像的一对：${min[1]}/${min[2]}，差异 ${min[0].toFixed(2)}`,min[0]>.12);
// 4 按键逻辑
const run=(fn)=>{const d=new L.Device();let now=0;const api={d,wait(s){for(let e=now+s;now<e;now+=.02){d.tick(now,.02);d.frame(now)}},press(k,s=.1){d.down(k,now);api.wait(s);d.up(k,now)},now:()=>now};fn(api);return d};
ok('普通权限短按银键同意',run(x=>{x.d.request(false,0);x.wait(1);x.press('R')}).ai==='act');
ok('0.8 秒内按键无效',!!run(x=>{x.d.request(false,0);x.wait(.3);x.press('R')}).ask);
ok('弹窗前就按住的键不会误批',!!run(x=>{x.d.down('R',0);x.wait(.1);x.d.request(false,x.now());x.wait(1.5);x.d.up('R',x.now())}).ask);
ok('危险操作短按不同意',!!run(x=>{x.d.request(true,0);x.wait(1);x.press('R',.5)}).ask);
ok('危险操作按满 1 秒同意',!run(x=>{x.d.request(true,0);x.wait(1);x.press('R',1.1)}).ask);
ok('红键短按拒绝，AI 继续',run(x=>{x.d.request(true,0);x.wait(1);x.press('L')}).ai==='think');
ok('红键长按拒绝并停下',(d=>!d.ask&&!d.ai)(run(x=>{x.d.request(false,0);x.wait(1);x.press('L',1.1)})));
ok('干活时长按红键叫停',!run(x=>{x.d.setAi('act',0);x.wait(1);x.press('L',1.1)}).ai);
ok('干活时红键按不满不叫停',run(x=>{x.d.setAi('act',0);x.wait(1);x.press('L',.6)}).ai==='act');
ok('没人理就一直等',!!run(x=>{x.d.request(false,0);x.wait(120)}).ask);
ok('番茄钟期间只留光点',(d=>!d.ask&&!!d.parked)(run(x=>{x.press('R');x.wait(.4);x.press('R');x.wait(.4);x.press('L');x.wait(.4);x.d.request(false,x.now());x.wait(1)})));
ok('说话时来的权限，松手再弹',(d=>!!d.ask&&!d.talk)(run(x=>{x.d.down('R',0);x.wait(.8);x.d.request(false,x.now());x.wait(1);x.d.up('R',x.now());x.wait(1)})));
ok('按五次银键回到桌宠',run(x=>{for(let i=0;i<5;i++){x.press('R');x.wait(.3)}}).page===0);
process.exit(bad?1:0);
