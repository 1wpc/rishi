// 在电脑上跑固件的绘图代码，和 ui.js 对比。编译：c++ -O2 -std=c++17 sim.cpp -o sim；输出 PPM 拼图
#include "../rishi/app.h"
#include <vector>
#include <string>
int main(int c,char**v){ fb=(uint16_t*)calloc(240*240,2);cov=(uint8_t*)calloc(240*240,1);grid=(uint8_t(*)[3])calloc(GN*GN,3);gfxInit();
 struct S{int s;float t;void(*f)(Device&);};auto z=[](Device&){};
 S L[]={{SC_HOME,3,z},{SC_THINK,3,z},{SC_ACT,3,[](Device&d){d.n=3;}},{SC_NIGHT,3,z},{SC_ASK,.8,z},{SC_ASK,.8,[](Device&d){d.danger=true;d.verb=3;d.demoHold=.5;}},{SC_ERR,3,z},{SC_OK,.5,z},{SC_NO,.5,z},{SC_STOP,1,z},{SC_TALK,.5,z},{SC_DONE,2,z},
 {SC_BOOT,1.75,z},{SC_BOOT,3,z},{SC_QUOTA,1,z},{SC_FOCUS,1,[](Device&d){d.run=true;d.f=24./1500;}},{SC_FISH,3,z},{SC_CHASE,.6,z},
 {SC_ASK,.8,[](Device&d){d.real=true;d.verb=0;strcpy(d.obj,"src/app.config.js");}},{SC_ASK,.8,[](Device&d){d.real=true;d.verb=6;d.wait=2;strcpy(d.obj,"node scripts/build.mjs --prod");}},{SC_ASK,.8,[](Device&d){d.real=true;d.verb=7;}},{SC_ASK,.8,[](Device&d){d.real=true;d.verb=8;strcpy(d.obj,"figma_{read}@|gjpqy");}},{SC_QUOTA,1,[](Device&d){d.q=1;d.rstMin=299;}},{SC_QUOTA,1,[](Device&d){d.week=true;d.rstDay=6;}},
 {SC_HOME,3,[](Device&d){d.pet=1;}},{SC_ACT,3,[](Device&d){d.pet=1;}},{SC_DONE,1,[](Device&d){d.pet=1;}},{SC_FOCUS,1,[](Device&d){d.run=d.brk=true;d.f=.1;}},{SC_FOCUS,1,[](Device&d){d.focusMin=45;}},{SC_HOME,3,[](Device&){TINT[0][0]={201,255,230};TINT[0][1]={63,167,201};}}};
 int n=sizeof L/sizeof*L,W=6*240,H=(n+5)/6*240;std::vector<uint8_t>o(W*H*3);
 for(int i=0;i<n;i++){memset(fb,0,115200);Device d;d.askAt=-9;L[i].f(d);d.draw(L[i].s,L[i].t,L[i].t);for(int y=0;y<240;y++)for(int x=0;x<240;x++){RGB q=get(x,y);uint8_t*p=&o[((i/6*240+y)*W+i%6*240+x)*3];p[0]=q.r;p[1]=q.g;p[2]=q.b;}}
 // 逻辑自检：防误触、危险操作要按满、叫停
 int bad=0;auto T=[&](bool k,const char*s){if(!k){bad++;fprintf(stderr,"不通过：%s\n",s);}};
 auto press=[](Device&d,int k,double t,double len){d.down(k,t);for(double u=0;u<len;u+=.03)d.tick(t+u,.03);d.tick(t+len,.03);d.up(k,t+len);};
 {Device d;d.request(false,0,10);press(d,1,10.3,.1);T(d.ask,"0.8 秒内按键无效");press(d,1,11,.1);T(!d.ask&&d.ai==AI_ACT,"普通权限短按同意");}
 {Device d;d.request(true,3,10);press(d,1,11,.5);T(d.ask,"危险操作短按不算");press(d,1,12,1.05);T(!d.ask&&d.ai==AI_ACT,"危险操作按满同意");}
 {Device d;d.request(true,3,10);press(d,0,11,.1);T(!d.ask&&d.ai==AI_THINK,"短按红键拒绝");}
 {Device d;d.request(false,0,10);for(double t=10;t<700;t+=1)d.tick(t,1);T(d.ask,"没人理一直等");}
 {Device d;d.setAi(AI_ACT,1);press(d,0,3,1.05);T(d.ai==0&&d.toast==SC_STOP,"长按红键叫停");}
 {Device d;press(d,1,1,.1);T(d.page==1,"银键翻页");for(int i=0;i<4;i++)press(d,1,2+i,.1);T(d.page==0,"翻一圈回来");}
 {Device d;d.request(false,0,1);d.down(0,3);d.down(1,3.05);d.up(0,3.2);d.up(1,3.25);T(!d.ask&&d.parked&&d.page==0,"两键同按稍后再说");}
 {Device d;press(d,1,1,.6);T(d.ai==AI_THINK&&!d.talk,"按住说话，松开发送");}
 {Device d;d.down(0,1);d.down(1,1.05);d.tick(2.7,.03);T(d.shot==0,"两键长按进摆拍");d.up(0,3);d.up(1,3);T(d.shot==0,"松手不跳画面");press(d,1,4,.1);T(d.shot==1,"摆拍换画面");press(d,0,5,.1);T(d.frozen>=0,"摆拍定格");d.down(0,6);d.down(1,6.05);d.tick(7.7,.03);d.up(0,8);d.up(1,8);T(d.shot<0&&d.page==0,"退出摆拍");}
 static std::string said;emit=[](const char*s){said=s;};
 {Device d;d.request(false,6,10);d.reqId=7;press(d,1,11,.1);T(said=="KEY ok 7"&&!d.reqId,"回报带请求编号");}
 {Device d;d.request(true,3,10);d.reqId=8;press(d,0,11,1.05);T(said=="KEY nostop 8"&&!d.ask,"长按红键拒绝并叫停");}
 {Device d;d.request(false,0,10);d.reqId=9;said="";d.drop();press(d,0,12,.1);T(!d.ask&&said=="KEY hit","撤下请求后按键不再回报");}
 {Device d;d.live=1;d.request(false,0,1);d.reqId=3;d.tick(5,.03);T(d.ask,"心跳正常");d.tick(11.5,.03);T(!d.ask&&d.off,"断线显示未连接");}
 {Device d;d.page=FOCUS;d.run=true;d.rest();T(d.run&&d.page==FOCUS,"空闲不打断番茄钟");d.request(false,0,1);d.reqId=4;T(d.parked,"番茄钟时请求先停靠");d.drop();T(!d.parked,"停靠的请求能撤下");}
 {Device d;T(d.setPages("031"),"设页面");std::string o;for(int i=0;i<4;i++){o+=char('0'+d.page);press(d,1,2+i,.1);}T(o=="0310","按自定顺序翻页，关掉的不出现");}
 {Device d;T(!d.setPages("10")&&!d.setPages("011")&&!d.setPages("05")&&!d.setPages("")&&!d.setPages("012345")&&d.cnt==5,"错误的顺序不生效");T(d.setPages("0"),"只留桌宠");press(d,1,2,.1);T(d.page==0,"只有一页时停在桌宠");}
 {Device d;d.page=FOCUS;d.run=true;d.setPages("01");T(d.page==0&&!d.run,"关掉正在用的番茄钟");}
 {Device d;d.focusMin=10;d.restMin=2;d.page=FOCUS;press(d,0,1,.1);T(d.run&&!d.brk,"开始专注");double t=2;for(;t<590;t+=1)d.tick(t,1);T(!d.brk,"没到点");for(;t<604;t+=1)d.tick(t,1);T(d.run&&d.brk&&d.mins==10,"专注到点进入休息");d.request(false,0,t);T(d.ask,"休息时请求照常弹出");d.drop();for(double e=t+125;t<e;t+=1)d.tick(t,1);T(!d.run&&!d.brk,"休息结束");}
 {Device d;d.parkAsk=false;d.page=FOCUS;d.run=true;d.request(false,0,1);T(d.ask,"设成照常弹出");}
 {Device d;d.night=true;press(d,1,1,.1);T(!d.night&&d.page==0,"夜里第一下只叫醒");press(d,1,3,.1);T(d.page==1,"再按才翻页");}
 fprintf(stderr,"逻辑检查：%d 项不通过\n",bad);
 printf("P6\n%d %d\n255\n",W,H);fwrite(o.data(),1,o.size(),stdout);return bad;}
