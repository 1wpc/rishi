// 日蚀灯语。12 颗可见灯：0 = 左下（挨着红键），11 = 右下（挨着银键）。
// 每个效果都是时间的函数，返回 12 个线性 RGB；预览、宣传片、固件都以它为准。
const Lamp=(()=>{
const N=12,TAU=Math.PI*2;
const C={warm:[1,.46,.16],ice:[.03,.33,1],amber:[1,.24,0],green:[.02,1,.1],red:[1,.012,.008],violet:[.42,.06,1],white:[1,.93,.8],moon:[.62,.78,1],gold:[1,.6,.14],pink:[1,.07,.38]};
const cl=(x,a=0,b=1)=>Math.min(b,Math.max(a,x)),sm=(a,b,x)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)};
const mul=(c,k)=>[c[0]*k,c[1]*k,c[2]*k],mix=(a,b,k)=>[0,1,2].map(j=>a[j]+(b[j]-a[j])*k),mx=(a,b)=>[0,1,2].map(j=>Math.max(a[j],b[j]));
const fr=f=>Array.from({length:N},(_,i)=>f(i)),blend=(a,b,k)=>fr(i=>mix(a[i],b[i],k)),dim=(a,k)=>fr(i=>mul(a[i],k)),OFF=fr(()=>[0,0,0]);
const br=(t,T)=>.5-.5*Math.cos(TAU*t/T);                       // 呼吸 0..1
const beat=(t,T)=>{t=(t%T)/T;return Math.max(Math.exp(-(((t-.12)/.07)**2)),.8*Math.exp(-(((t-.36)/.08)**2)))}; // 心跳两下
const hue=h=>[0,1,2].map(j=>cl(Math.abs(((h*6+[0,4,2][j])%6+6)%6-3)-1)**2);
const sun=x=>x<.5?mix([1,.55,.08],[1,.16,.1],x*2):mix([1,.16,.1],[.85,.04,.5],x*2-1);
const arc=(q,t,col)=>fr(i=>{let k=cl(q*N-i);if(q<.2&&i===Math.ceil(q*N)-1)k*=.15+.85*br(t,1.8);return mul(col,k*(.86+.06*Math.sin(TAU*t/6))+.012)});
// ---- 持续状态 ----
const loop={
 quota:(t,p)=>arc(p.q??.7,t,C.warm),
 week:(t,p)=>arc(p.w??.45,t,C.moon),
 think:t=>fr(i=>mul(C.ice,.1+.62*br(t-Math.abs(i-5.5)*.09,4))),
 act:(t,p)=>{const n=p.n||1;return fr(i=>{let k=0;for(let j=0;j<n;j++){const h=((t/2.4+j/n)*16)%16,d=(h-i+16)%16;k=Math.max(k,Math.exp(-d/(2.7/Math.sqrt(n))),d>15?d-15:0)}return mul(C.ice,.035+k*1.05)})},
 ask:t=>{const p=br(t,1.6);return fr(i=>i<3?mul(C.red,.6):i>8?mul(C.green,.85):i>3&&i<8?mul(C.amber,.2+.8*p):[0,0,0])},
 danger:(t,p)=>{const b=beat(t,1.5),h=p.hold||0;return fr(i=>{const k=cl(h*N-(N-1-i));const a=i<2?mul(C.red,.6):i===11?mul(C.green,.25+.6*br(t,1.5)):i>2&&i<10?mul(C.amber,.12+.88*b):[0,0,0];return mix(a,C.green,k)})},
 error:t=>fr(i=>i===5||i===6?[0,0,0]:mul(C.red,.12+.55*br(t,3))),
 talk:t=>fr(i=>mul(C.violet,.14+.86*Math.max(0,Math.sin(TAU*(t*1.05-Math.abs(i-5.5)/8)))**2)),
 offline:t=>fr(i=>mul(C.moon,i===0?.35*br(t,2.4):i===11?.35*br(t+1.2,2.4):.004)),
 focus:(t,p)=>{const r=(1-(p.f??.35))*N,e=p.pause?.35+.35*br(t,3):.9;return fr(i=>{let k=cl(r-i);if(i===Math.ceil(r)-1)k*=.55+.45*br(t,2);return mul(sun(i/11),k*e+.01)})},
 rest:(t,p)=>{const r=(p.f??.6)*N;return fr(i=>mul(sun(i/11),cl(r-i)*(.25+.25*br(t,5))+.01))},
 fish:t=>fr(i=>{const w=.5+.5*Math.sin(i*.9-t*1.1),v=.5+.5*Math.sin(i*.45+t*.7);return mul(mix([0,.2,.5],[0,.75,.42],v),.12+.6*w*w)}),
 chase:(t,p)=>fr(i=>{const d=(p.pos-i)*(p.dir||1),k=Math.max(d>=0?Math.exp(-d/1.1):cl(1+d));return mx(mul(C.white,k),i===p.gap?mul(C.pink,.75):[0,0,0])}),
 sleep:t=>fr(i=>mul(C.moon,i===5?.05+.03*br(t,8):0))
};
// ---- 一次性效果：[时长, (t, 底层画面, 参数)=>画面] ----
const dot=(i,x,w=.8)=>Math.exp(-(((i-x)/w)**2));
const fx={
 tapR:[.3,(t,b)=>fr(i=>mx(mul(b[i],.55),mul(C.white,dot(i,11-t*17)*(1-t/.3))))],
 tapL:[.3,(t,b)=>fr(i=>mx(mul(b[i],.55),mul(C.white,dot(i,t*17)*(1-t/.3))))],
 arrive:[.8,(t,b)=>{const k=sm(0,.7,t)*6.2;return fr(i=>{const e=Math.min(i,11-i);return mix(mul(b[i],.25*(1-t/.8)),C.amber,cl(k-e))})}],
 ok:[1,(t,b)=>{const a=sm(0,.35,t)*13,z=sm(.5,.95,t)*13;return fr(i=>{const d=11-i,k=cl(a-d)*(1-cl(z-d));return mx(mul(b[i],sm(.6,1,t)*cl(z-d)),mul(C.green,k))})}],
 no:[.9,(t,b)=>{const h=t<.3?sm(0,.3,t)*7:7*(1-sm(.36,.75,t));return blend(fr(i=>mul(C.red,cl(h-i))),b,sm(.7,.9,t))}],
 stop:[1.2,(t,b)=>t<.12?fr(()=>C.red):blend(OFF,b,sm(.7,1.2,t))],
 start:[1,(t,b,p)=>{const w=loop.quota(0,p),k=sm(0,.6,t)*13.5;return fr(i=>mx(mul(w[i],1-cl(k-i)),mul(b[i],sm(.55,1,t))))}],
 done:[2,(t,b,p)=>{const g=p.c||C.gold;if(t<.25)return dim(b,1-sm(0,.2,t));const r=t<.5?0:sm(.5,1.05,t)*10,f=sm(.25,.38,t);const a=fr(i=>{const d=Math.abs(i-8);return mx(mul(C.white,f*dot(i,8,.75)*1.6*(1-sm(.9,1.4,t))),mul(mix(C.white,g,sm(0,4,d)),cl(r-d)))});return blend(a,b,sm(1.35,2,t))}],
 big:[5,(t,b,p)=>{if(t<1.2)return fx.done[1](t,b,p);const a=fr(i=>mul(hue(i/12-t*.42),.95)),k=sm(1.05,1.6,t);return blend(blend(fx.done[1](1.2,b,p),a,k),b,sm(4.1,5,t))}],
 reset:[1.6,(t,b)=>{const h=sm(0,1.1,t)*12.5;return blend(fr(i=>mx(mul(C.warm,cl(h-i)),mul(C.white,dot(i,h,.8)*(1-sm(1,1.2,t))))),b,sm(1.2,1.6,t))}],
 link:[.9,(t,b)=>{const h=sm(0,.5,t)*5.5;return blend(fr(i=>mul(C.moon,Math.max(dot(i,h),dot(i,11-h))+(t>.45?.6*(1-sm(.45,.9,t)):0))),b,sm(.55,.9,t))}],
 fail:[1,(t,b)=>{const k=Math.max(Math.exp(-(((t-.12)/.09)**2)),Math.exp(-(((t-.52)/.09)**2)));return blend(fr(()=>mul(C.red,k)),b,sm(.75,1,t))}],
 drain:[.35,(t,b,p)=>{const h=(p.h||0)*(1-t/.35)*N;return fr(i=>mix(b[i],p.left?C.red:C.green,cl(h-(p.left?i:11-i))))}],
 locked:[.25,(t,b)=>dim(b,.45+.55*t/.25)],
 poke:[.6,(t,b)=>fr(i=>mx(mul(b[i],.6),mul(C.pink,dot(Math.abs(i-5.5),t*11,1.1)*(1-t/.6))))],
 feed:[1,(t,b)=>fr(i=>mx(b[i],mul([.5,1,.7],dot(i,t*13,1.2)*(1-t))))],
 hit:[.4,(t,b)=>fr(()=>mul(C.pink,1-t/.4))],
 miss:[.45,(t,b)=>dim(b,.15+.85*sm(.2,.45,t))]
};
// 需要你：叠在当前页面上的光点（稍后再说 / 番茄钟期间）
const parked=(b,t)=>{const k=.15+.85*beat(t,2.2);return fr(i=>i===5||i===6?mul(C.amber,k):mul(b[i],i===4||i===7?0:.22))};
const stopFill=(b,h)=>fr(i=>mix(b[i],C.red,cl(h*N-i)));

// ---- 设备逻辑：和《产品功能与操作逻辑》一致 ----
const PAGES=['pet','quota','focus','fish','chase'];
class Device{
 constructor(){this.reset()}
 reset(){Object.assign(this,{page:0,ai:null,n:1,q:.7,w:.45,week:false,ask:null,askAt:0,parked:null,err:false,off:false,night:false,talk:false,f:.35,run:false,pause:false,fishT:0,ch:null,held:{},fxs:null,face:null,log:'空闲，灯弧显示 5 小时额度还剩 70%'})}
 play(n,now,p={}){this.fxs={n,t:now,p}}
 say(s){this.log=s}
 setAi(a,now,n=1){this.err=false;this.off=false;this.night=false;const was=this.ai;this.ai=a;this.n=n;if(a&&!was)this.play('start',now);this.say(a==='think'?'AI 在想：整段冰蓝慢慢呼吸':n>1?`${n} 个任务同时在跑：${n} 颗彗星`:'AI 在动手：一颗冰蓝彗星绕圈')}
 finish(now,big){this.ai=null;this.ask=this.parked=null;this.face=['done',now+(big?5:3)];this.play(big?'big':'done',now);this.say(big?'大活干完：钻石环，再加一轮彩虹':'完成：钻石环，一点白光炸开，铺成金色')}
 request(danger,now){this.err=this.off=this.night=false;this.ai=this.ai||'act';const a={danger};if(PAGES[this.page]==='focus'&&this.run){this.parked=a;this.say('番茄钟期间：只在顶部亮琥珀光点');return}
  if(this.talk){this.wait=a;return}this.open(a,now)}
 open(a,now){this.ask=a;this.askAt=now;this.parked=null;this.held={};this.play('arrive',now);this.say(a.danger?'危险操作：按住银键 1 秒才同意，红键拒绝':'请求权限：右边绿，按银键同意；左边红，按红键拒绝')}
 fail(now){this.ask=this.parked=null;this.ai=null;this.err=true;this.play('fail',now);this.say('出错：红色闪两下，灯弧从中间断开')}
 down(k,now){if(!this.held[k])this.held[k]={t:now,used:false}}
 up(k,now){const h=this.held[k];delete this.held[k];if(!h||h.used){if(this.talk&&k==='R'){this.talk=false;this.say('说完了，交给 AI');if(this.wait){this.open(this.wait,now);this.wait=null}else this.setAi('think',now)}return}
  const d=now-h.t;
  if(this.ask){if(h.t-this.askAt<.8){this.play('locked',now);this.say('弹窗刚出来 0.8 秒内按键无效，防止误批');return}
   if(k==='L')return this.answer(false,now);if(!this.ask.danger)return this.answer(true,now);
   this.play('drain',now,{h:cl(d)});this.say('没按满 1 秒，绿光退回去，不算同意');return}
  if(this.err){this.err=false;this.play(k==='R'?'tapR':'tapL',now);this.say('知道了，出错提示收起');return}
  if(k==='L'&&d>.35&&this.canStop()){this.play('drain',now,{h:cl(d),left:true});this.say('没按满 1 秒，红光退回去');return}
  if(k==='R'){if(this.parked&&PAGES[this.page]==='focus'){this.open(this.parked,now);return}
   this.page=(this.page+1)%PAGES.length;this.play('tapR',now);this.enter(now);return}
  this.action(now)}
 enter(now){const g=PAGES[this.page];this.week=false;if(g==='chase')this.ch={t:now,gap:7,sp:6,score:0};this.say({pet:'桌宠页：灯弧是 5 小时额度',quota:'额度页：按红键看周额度',focus:'番茄钟：按红键开始',fish:'鱼缸：水光流动，按红键喂食',chase:'追光：白点碰到粉色灯时按红键'}[g])}
 action(now){const g=PAGES[this.page];
  if(g==='pet'){this.play('poke',now);this.say('逗它一下：粉色涟漪')}
  else if(g==='quota'){this.week=!this.week;this.play('tapL',now);this.say(this.week?'月白色：周额度还剩 45%':'暖白色：5 小时额度还剩 70%')}
  else if(g==='focus'){if(!this.run){this.run=true;this.pause=false;this.f=0;this.say('专注开始：晚霞色灯弧随时间变短（演示里加速）')}else{this.pause=!this.pause;this.say(this.pause?'暂停：灯弧变暗，慢慢呼吸':'继续')}this.play('tapL',now)}
  else if(g==='fish'){this.play('feed',now);this.say('喂食：一道亮光游过去')}
  else{const x=this.ball(now).pos,ok=Math.abs(x-this.ch.gap)<.9;if(ok){this.ch={t:now,gap:(this.ch.gap+5)%10+1,sp:this.ch.sp+.8,score:this.ch.score+1}}else this.ch={...this.ch,t:now,sp:6,score:0};this.play(ok?'hit':'miss',now);this.say(ok?`接住了，连中 ${this.ch.score} 次`:'没接住，从头来')}}
 canStop(){const g=PAGES[this.page];return (g==='pet'||g==='quota')?!!this.ai:g==='focus'?this.run:false}
 answer(ok,now){this.ask=null;this.play(ok?'ok':'no',now);this.ai=ok?'act':'think';this.n=1;this.say(ok?'同意：绿光从银键扫过去，一路放行':'拒绝：红光从红键冲出，到一半弹回来')}
 both(now){this.held={};this.talk=false;if(this.ask){this.parked=this.ask;this.ask=null;this.page=0;this.play('tapL',now);this.say('稍后再说：顶部留一颗琥珀光点')}else if(this.parked&&this.page===0)this.open(this.parked,now);else{this.page=0;this.play('tapR',now);this.say('回到桌宠页')}}
 ball(now){const s=(now-this.ch.t)*this.ch.sp,m=s%22;return m<11?{pos:m,dir:1}:{pos:22-m,dir:-1}}
 tick(now,dt){
  if(this.run&&!this.pause){this.f+=dt/12;if(this.f>=1){this.run=false;this.f=0;this.play('done',now,{c:C.pink});this.say('专注结束：粉金色的钻石环')}}
  for(const k of['R','L']){const h=this.held[k];if(!h||h.used)continue;const d=now-h.t;
   if(this.ask){if(h.t-this.askAt<.8)continue;if(k==='R'&&this.ask.danger&&d>=1){h.used=true;this.answer(true,now)}else if(k==='L'&&d>=1){h.used=true;this.ask=null;this.ai=null;this.play('stop',now);this.say('拒绝并叫停：红光蓄满，全灭')}}
   else if(k==='R'&&d>=.45&&!this.talk&&!this.err){h.used=true;this.talk=true;this.say('按住说话：紫色从中间往两边荡开')}
   else if(k==='L'&&d>=1&&this.canStop()){h.used=true;const g=PAGES[this.page];if(g==='focus'){this.run=false;this.f=0;this.say('放弃这一轮')}else{this.ai=null;this.say('叫停：红光蓄满，像拉闸一样全灭')}this.play('stop',now)}}
 }
 base(now){const g=PAGES[this.page],p={q:this.q,w:this.w,n:this.n};let b;
  if(this.off)return loop.offline(now);if(this.night)return loop.sleep(now);
  if(this.ask){const h=this.held.R;b=this.ask.danger?loop.danger(now,{hold:h&&h.t-this.askAt>=.8?cl(now-h.t):0}):loop.ask(now);const l=this.held.L;if(l&&l.t-this.askAt>=.8&&now-l.t>.3)b=stopFill(b,now-l.t);return b}
  if(this.err)return loop.error(now);if(this.talk)return loop.talk(now);
  if(g==='focus')b=loop.focus(now,{f:this.run?this.f:0,pause:this.pause||!this.run});else if(g==='fish')b=loop.fish(now);else if(g==='chase')b=loop.chase(now,{...this.ball(now),gap:this.ch.gap});
  else if(this.week)b=loop.week(now,p);else b=this.ai?loop[this.ai](now,p):loop.quota(now,p);
  const l=this.held.L;if(l&&!l.used&&this.canStop()&&now-l.t>.2)b=stopFill(b,now-l.t);
  return this.parked?parked(b,now):b}
 frame(now){const b=this.base(now),f=this.fxs;if(!f)return b;const t=now-f.t,[d,fn]=fx[f.n];if(t>=d){this.fxs=null;return b}return fn(t,b,{q:this.q,...f.p})}
 screen(now){if(this.ask||this.parked)return'wait';if(this.face&&now<this.face[1])return'done';return this.ai?'work':'idle'}
}
return{N,C,loop,fx,parked,stopFill,Device,OFF};
})();
if(typeof module!=='undefined')module.exports=Lamp;
