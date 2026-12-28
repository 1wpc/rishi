# 从灯语预览页改出界面预览页，灯效直接引用 ../../灯语/源文件/lamp.js，两边始终一致
import base64,re
b=lambda f,m:f'data:image/{m};base64,'+base64.b64encode(open(f,'rb').read()).decode()
L='../../灯语/源文件/'; s=open(L+'page.html').read()
def r(a,b,n=1):
    global s
    assert s.count(a)>=1,a[:60]; s=s.replace(a,b,n)
r('日蚀灯语预览','日蚀界面预览')
s=re.sub(r'<meta name="claude:search" content="[^"]*">','<meta name="claude:search" content="日蚀桌面摆件的小屏界面预览。左边是银色圆环产品的近景，棱镜里实时显示 240×240 界面，可以点按红键和银键操作；右边列出全部画面：桌宠、额度、番茄钟、鱼缸、请求权限、完成等，灯光同步变化。深色背景。也叫 UI 模拟器、小屏幕界面演示。">',s)
r('.g{display:grid;grid-template-columns:repeat(auto-fill,minmax(126px,1fr));gap:8px}','.g{display:grid;grid-template-columns:repeat(auto-fill,minmax(128px,1fr));gap:20px 12px}')
r('.g button{display:block;padding:10px 12px 12px;text-align:left;border-color:transparent;background:#1d2024}.g button:hover{background:#262a2f}.g button.on{border-color:var(--sil)}','.g button{display:grid;align-content:start;padding:0;text-align:left;border:0;border-radius:4px}.g button:hover canvas,.g button.on canvas{outline:2px solid var(--sil);outline-offset:2px}')
r('.g canvas{display:block;width:92px;height:74px;margin:0 auto 4px}','.g canvas{display:block;width:100%;aspect-ratio:1;background:#000;margin-bottom:8px}')
r('<h1>日蚀灯语</h1>','<h1>日蚀界面</h1>')
s=re.sub(r'<p>颜色说是什么事.*?</p>','<p>黑色在棱镜里就是空气，所以没有边框、没有底板，只让一样东西浮在中间。点画面查看，也能直接按红键和银键操作。</p>',s)
r('<button id="env" aria-pressed="false">白天环境</button>','<button id="zoom" aria-pressed="false">凑近看</button><button id="pet">换成像素人</button><button id="env" aria-pressed="false">白天环境</button>')
s=re.sub(r'<small>.*?</small>','<small>右边是屏幕原始画面；左边是它反射进棱镜后的样子，亮度按半透膜的损失估算。文件名、时间和数字都是示例。番茄钟加速到 12 秒一轮。</small>',s,flags=re.S)
r('<script>/*LAMP*/</script>','<script>'+open(L+'lamp.js').read()+'</script><script>'+open('ui.js').read()+'</script>')
r('/*LED*/',b('a_led.jpg','jpeg')); r('/*ENV*/',b('a_env.jpg','jpeg'))
r("D=new Lamp.Device(),","D=new Lamp.Device(),V=new UI.View(),")
# 画面列表
i=s.index('const G=['); j=s.index('const T=[];')
s=s[:i]+'''const mi=new Image();mi.src='/*MAN*/';UI.setMan(mi);const Y=UI.S,pt=()=>({pet:V.pet,N:96}),lp=(k,d,o={})=>(c,t)=>Y[k](c,t%d,{...pt(),...o});
const at=k=>(c,t,o)=>Y[k](c,t,{...pt(),...o}),ask=(danger,meta,wait=1)=>()=>{D.setAi('act',now);D.request(danger,now);D.ask.meta=meta;D.ask.wait=wait};
const G=[
['桌宠',[
['待命','慢慢流动，没有文字',at('home'),()=>D.say('桌宠：平时只有它，不放任何文字')],
['思考','几团液体绕着转',at('think'),()=>D.setAi('think',now)],
['三个任务','几颗卫星就是几个任务，和灯环彗星同步',(c,t)=>Y.act(c,t,{...pt(),n:3}),()=>D.setAi('act',now,3)],
['夜里','时钟调暗，沉在底部睡觉',(c,t)=>Y.night(c,t,{}),()=>{D.night=true;D.say('夜里：暗暗的时钟，它在底下睡觉')}]]],
['需要你',[
['请求权限','一个动作、一个对象，下面对着两颗键',at('ask'),ask(false,['改文件','app.js'])],
['危险操作','提醒先看电脑，绿线要按住蓄满',(c,t)=>{const u=t%5;Y.ask(c,t,{verb:'删文件',on:'先看电脑',danger:true,hold:u>3?Math.min(1,u-3):0})},ask(true,['删文件','先看电脑'])],
['排队','几颗琥珀就是几件事',(c,t)=>Y.ask(c,t,{verb:'跑测试',on:'npm test',wait:3}),ask(false,['跑测试','npm test'],3)],
['出错','碎成几块',at('error'),()=>D.fail(now)]]],
['你的回应',[
['同意','画一个勾',lp('ok',1.6),()=>{D.setAi('act',now);D.answer(true,now)}],
['拒绝','叉，抖一下',lp('no',1.6),()=>{D.setAi('act',now);D.answer(false,now)}],
['叫停','像老电视关机，收成一条线',lp('stop',2.2),()=>{D.play('stop',now);D.say('叫停：画面收成一条线，和灯环一起熄灭')}],
['说话','松开就发出去',at('talk'),()=>{D.talk=true;D.say('按住银键说话，松开发送')}]]],
['完成与开机',[
['完成','绽开再收拢，告诉你用了多久',lp('done',4,{min:3}),()=>D.finish(now)],
['大活干完','跑了十分钟以上才有',lp('done',4.6,{big:true,min:26}),()=>D.finish(now,true)],
['开机','黑日滑过太阳，亮一颗钻石',lp('boot',3.8),()=>{V.bootAt=now;D.play('reset',now);D.say('开机：一次完整的日食')}],
['未连接','两个环，碰不到一起',at('off'),()=>{D.off=true;D.say('和电脑断开')}]]],
['其他页面',[
['5 小时额度','只放一个大数字',(c,t)=>Y.quota(c,t,{}),()=>{D.page=1;D.enter(now)}],
['周额度','按红键切换',(c,t)=>Y.quota(c,t,{q:45,week:true}),()=>{D.page=1;D.week=true;D.say('周额度还剩 45%')}],
['番茄钟','分钟很大，秒很小，不催人',(c,t)=>{const r=1476-t%60;Y.focus(c,t,{m:Math.floor(r/60),s:Math.floor(r%60)})},()=>{D.page=2;D.action(now)}],
['赛博鱼缸','按红键喂食',(c,t)=>Y.fish(c,t,{feed:t%9<3?t%9:null}),()=>{D.page=3;D.enter(now)}],
['追光','盯着灯环，中间只记分',(c,t)=>Y.chase(c,t,{n:t%6<3?0:7}),()=>{D.page=4;D.enter(now)}],
['番茄钟就绪','按红键开始',(c,t)=>Y.focus(c,t,{m:25,state:'ready'}),()=>{D.page=2;D.enter(now)}]]]];
'''+s[j:]
r('<canvas width="184" height="148"></canvas>','<canvas width="240" height="240"></canvas>')
i=s.index("const mini=(c,f)=>"); j=s.index('// 流程演示'); s=s[:i]+"const mini=T=>{const c=T.c;c.setTransform(1,0,0,1,0,0);c.globalAlpha=1;c.globalCompositeOperation='source-over';c.fillStyle='#000';c.fillRect(0,0,240,240);T.f(c,now)};let mk=0;\n"+s[j:]
r("if(n++%2===0)for(const t of T)if(t.vis)mini(t.c,t.f(now));","{const W=T.filter(t=>t.vis);for(let i=0;i<3&&i<W.length;i++)mini(W[mk++%W.length])}")
s=re.sub(r"const css=c=>.*?;\n",'',s,flags=re.S)
r("$('env').onclick=","$('zoom').onclick=()=>{near=!near;$('zoom').textContent=near?'看整机':'凑近看';$('zoom').setAttribute('aria-pressed',near)};$('pet').onclick=()=>{V.pet=V.pet==='man'?'cloud':'man';$('pet').textContent=V.pet==='man'?'换成流体云':'换成像素人'};$('env').onclick=")
r("play=()=>{mark(null);D.reset();","play=()=>{mark(null);D.reset();V.bootAt=now;")
r("[[1.6,()=>D.setAi('think',now)],[5.2,()=>D.setAi('act',now)],[9,","[[0,()=>D.play('reset',now)],[4.6,()=>D.setAi('think',now)],[7.4,()=>D.setAi('act',now)],[10,")
for a,q in(('12.4','13.2'),('16,','16.4,'),('19.6','20')): r('['+a,'['+q)
# 混光着色器：近景 + 屏幕按实测位置叠进棱镜
i=s.index("FS=`"); j=s.index("if(!g)D.log")
s=s[:i]+'''FS=`precision highp float;varying vec2 v;uniform sampler2D A,B,Q;uniform vec3 c[12];uniform vec2 r;uniform float base,amb,z;
vec3 s(sampler2D t,vec2 u,float n,vec2 g){vec2 q=clamp(u,vec2(.0015),vec2(.9985));vec2 o=vec2(mod(n,g.x),floor(n/g.x+.001));vec3 x=texture2D(t,(o+q)/g).rgb;return x*x;}
vec3 ui(vec2 u){vec2 p=(u-vec2(.36241,.39704))/vec2(.27426,.27361);vec2 k=step(vec2(0.),p)*step(p,vec2(1.));vec3 x=pow(texture2D(Q,p).rgb,vec3(2.2))*k.x*k.y;return x;}
void main(){float w=r.x/r.y;vec2 u=vec2(v.x,1.-v.y)-.5;if(w<1.)u.y/=w;else u.x*=w;u=u/mix(1.,2.55,z)+mix(vec2(.5),vec2(.4995,.533),z);
float f=smoothstep(-.3,.03,u.y)*smoothstep(1.3,.97,u.y);vec3 x=s(B,u,base,vec2(3.,1.))*amb*f+ui(u)*1.25;for(int i=0;i<12;i++)x+=s(A,u,float(i),vec2(4.,3.))*c[i]*1.55;
x=1.-exp(-x*2.);gl_FragColor=vec4(pow(x,vec3(1./2.2)),1.);}`;
'''+s[j:]
r("['A','B','c','r','base','scr','amb']","['A','B','Q','c','r','base','amb','z']")
r("im.src=IMG[n]})}","im.src=IMG[n]});g.activeTexture(g.TEXTURE2);g.bindTexture(g.TEXTURE_2D,g.createTexture());for(const[a,b]of[[g.TEXTURE_MIN_FILTER,g.LINEAR],[g.TEXTURE_MAG_FILTER,g.LINEAR],[g.TEXTURE_WRAP_S,g.CLAMP_TO_EDGE],[g.TEXTURE_WRAP_T,g.CLAMP_TO_EDGE]])g.texParameteri(g.TEXTURE_2D,a,b);g.uniform1i(U.Q,2)}")
r("const SC={idle:3,work:4,wait:5,done:6};let last","let near=false,zz=0,last")
r("g.uniform1f(U.scr,SC[D.screen(now)]);","zz+=((near?1:0)-zz)*.14;g.uniform1f(U.z,zz);g.activeTexture(g.TEXTURE2);g.texImage2D(g.TEXTURE_2D,0,g.RGB,g.RGB,g.UNSIGNED_BYTE,V.render(D,now));")
r("window.__demo={D,","window.__demo={D,V,near:x=>{near=x;zz=x?1:0},")
r('story=null;D.reset();mark(e);','story=null;V.bootAt=null;V.toast=null;D.reset();mark(e);'); r('const user=()=>{','const user=()=>{V.bootAt=null;')
r('/*MAN*/',b('man.png','png'))
open('../界面预览.html','w').write(s); print(len(s)//1024,'KB')
