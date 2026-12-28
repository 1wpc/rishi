# 生成设置窗口界面稿。画面和灯效直接引用 界面/ 与 灯语/ 的源文件，产品图沿用界面预览的素材
import base64,os
os.chdir(os.path.dirname(os.path.abspath(__file__)))
U='../../界面/源文件/'; L='../../灯语/源文件/'
b=lambda f,m:f'data:image/{m};base64,'+base64.b64encode(open(f,'rb').read()).decode()
def r(s,a,c):
    assert s.count(a)==1,(s.count(a),a[:70]); return s.replace(a,c)
lamp=open(L+'lamp.js').read()
lamp=r(lamp,"const N=12,TAU=Math.PI*2;","const N=12,TAU=Math.PI*2,CFG={min:25,low:.2,left:'2:14',day:'周一'};")
lamp=r(lamp,"return{N,C,loop","return{N,PAGES,CFG,C,loop"); lamp=r(lamp,"if(q<.2&&","if(q<CFG.low&&")
ui=open(U+'ui.js').read()
ui=r(ui,"['pet','quota','focus','fish','chase'][D.page]","Lamp.PAGES[D.page]")
ui=r(ui,"1500*(1-","Lamp.CFG.min*60*(1-"); ui=r(ui,"{m:25,state:'ready'}","{m:Lamp.CFG.min,state:'ready'}")
ui=r(ui,"low:D.q<.2}","low:D.q<Lamp.CFG.low,left:Lamp.CFG.left}"); ui=r(ui,"txt(c,'周一重置'","txt(c,Lamp.CFG.day+'重置'")
ui=r(ui,"return{S,P,","return{S,TINT,P,")
p=open('../../界面/界面预览.html').read()
gl=p[p.index("const cv=$('gl')"):p.index("let near=false")]
gl=gl.replace("if(!g)D.log='这个浏览器不支持 WebGL，请看右边的小灯弧';","if(!g)D.log='这个浏览器显示不了产品预览';")
s=open('page.html').read()
i=gl.index("const VS="); 
for a,c in(('/*LAMP*/',lamp),('/*UI*/',ui),('/*GL*/',gl),('/*LED*/',b(U+'a_led.jpg','jpeg')),('/*ENV*/',b(U+'a_env.jpg','jpeg')),('/*MAN*/',b(U+'man.png','png'))): s=r(s,a,c)
open('../设置窗口界面稿.html','w').write(s); print(len(s)//1024,'KB')
