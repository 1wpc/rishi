# 把屏幕上要用的字转成点阵，生成 ../rishi/glyphs.h。
# 用法：python3 make_glyphs.py <Chrome 路径> <临时目录> <中文字体文件> <英文字体文件>
# 中文字体只用来画固定的几十个词；英文字体会画出整套字母，必须选允许再分发的（例如 SIL OFL）。字体文件不要放进仓库。
import sys,subprocess,json,re,os,pathlib
chrome,tmp,zh,en=sys.argv[1:5]; H=pathlib.Path(__file__).parent
T=[('本周',28,'c'),('周一重置',28,'c'),('小时',28,'l'),('重置',28,'l'),('分钟',28,'l'),('暂停',28,'c'),('红键开始',28,'c'),('连中',28,'c'),('碰到就按',36,'c'),
('改文件',54,'c'),('跑测试',54,'c'),('建文件',54,'c'),('删文件',54,'c'),('推代码',54,'c'),('装软件',54,'c'),('app.js',28,'c'),('npm test',28,'c'),('ui.css',28,'c'),('先看电脑',28,'c'),
('拒绝',30,'l'),('按住',30,'r'),('同意',30,'r'),('已停',48,'c'),('松开发送',28,'c'),('完成',50,'c'),('大功告成',46,'c'),('出错了',46,'c'),('看电脑',28,'c'),('未连接',34,'c'),('日蚀',34,'c'),
('调方向',34,'c'),('红键换',28,'c'),('银键存',28,'c'),
('跑命令',54,'c'),('连网络',54,'c'),('用工具',54,'c'),('休息',28,'c')]+[(f'周{d}重置',28,'c') for d in '一二三四五六日']+[(chr(c),24,'l') for c in range(33,127)]
E=['WEEK','WEEKRST','HOUR','RESET','MIN','PAUSE','PRESSRED','COMBO','HITIT','V0','V1','V2','V3','V4','V5','O0','O1','O2','LOOKPC','NO','HOLD','YES','STOPPED','RELEASE','DONE','BIGDONE','ERR','SEEPC','OFFLINE','NAME','CALIB','CALRED','CALSIL','V6','V7','V8','REST']+[f'R{i}' for i in range(7)]+[f'A{c}' for c in range(33,127)]
D=[(84,1.3,'0123456789'),(24,1.6,'%'),(21,2,'0123456789:'),(108,1.15,'0123456789'),(26,1.8,'0123456789'),(96,1.25,'0123456789'),(58,1.3,'0123456789:')]
ui=(H/'../../界面/源文件/ui.js').read_text(); G=re.search(r'const G=(\{.*?\});',ui).group(1); url=lambda p:pathlib.Path(p).resolve().as_uri()
html=f'''<meta charset=utf-8><style>@font-face{{font-family:ZH;src:url("{url(zh)}")}}@font-face{{font-family:EN;src:url("{url(en)}")}}</style><pre id=o></pre><script>(async()=>{{for(const f of['ZH','EN'])await document.fonts.load('50px '+f,'日A');const G={G},T={json.dumps(T)},D={json.dumps(D)};
const c=Object.assign(document.createElement('canvas'),{{width:300,height:200}}).getContext('2d',{{willReadFrequently:true}}),out=[];
const grab=(ax,ay,adv)=>{{const d=c.getImageData(0,0,300,200).data;let a=300,b=200,e=-1,f=-1;for(let y=0;y<200;y++)for(let x=0;x<300;x++)if(d[(y*300+x)*4+3]>7){{a=Math.min(a,x);e=Math.max(e,x);b=Math.min(b,y);f=Math.max(f,y)}}
let s='';for(let y=b;y<=f;y++)for(let x=a;x<=e;x++)s+=Math.round(d[(y*300+x)*4+3]/17).toString(16);out.push([a-ax,b-ay,e-a+1,f-b+1,adv,s]);c.clearRect(0,0,300,200)}};
c.fillStyle=c.strokeStyle='#fff';
for(const[s,z,al]of T){{c.font=`${{z}}px ${{/^[\\x21-\\x7e ]+$/.test(s)?'EN':'ZH'}}`;c.textBaseline='middle';c.textAlign={{c:'center',l:'left',r:'right'}}[al];c.letterSpacing='0px';const v=c.measureText(s).width+s.length-1;c.letterSpacing=al==='c'?'2px':'1px';const x={{c:150,l:40,r:260}}[al];c.fillText(s,x+(al==='c'?1:0),100);grab(x,100,v)}}
for(const[h,w,ds]of D)for(const d of ds){{const k=h/16;c.save();c.translate(60,100-h/2);c.scale(k,k);c.lineCap=c.lineJoin='round';c.lineWidth=d===':'?w*1.5:w;c.stroke(new Path2D(G[d]));c.restore();grab(60,100,0)}}
document.getElementById('o').textContent='@@'+JSON.stringify(out)+'@@'}})()</script>'''
p=os.path.join(tmp,'gl.html'); open(p,'w').write(html)
o=subprocess.run([chrome,'--headless','--disable-gpu','--allow-file-access-from-files','--virtual-time-budget=9000','--dump-dom','file://'+p],capture_output=True,text=True,timeout=60).stdout
R=json.loads(re.search(r'@@(\[\[.*?\]\])@@</pre>',o,re.S).group(1)); data=bytearray(); rows=[]
for ox,oy,w,h,adv,s in R:
    rows.append(f'{{{ox},{oy},{w},{h},{round(adv)},{len(data)}}}')
    for y in range(h):
        r=s[y*w:(y+1)*w]; r+='0'*(len(r)%2); data+=bytes.fromhex(r)
n=len(T); base=n; sets=[]
for h,w,ds in D: sets.append((h,base)); base+=len(ds)
out='// 由 源文件/make_glyphs.py 生成，不要手改\n#pragma once\n#include <stdint.h>\nstruct Glyph{int16_t ox,oy;uint16_t w,h,adv;uint32_t off;};\nenum Txt{'+','.join('T_'+e for e in E)+'};\n'
out+='enum{'+','.join(f'N{h}={b}' for h,b in sets)+'};\nstatic const Glyph GL[]={'+',\n'.join(rows)+'};\nstatic const uint8_t GD[]={'+','.join(map(str,data))+'};\n'
(H/'../rishi/glyphs.h').write_text(out); print(len(R),'个字形',len(data)//1024,'KB')
