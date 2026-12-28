(()=>{document.getElementById('sheet')?.remove();const sh=document.createElement('canvas'),x=sh.getContext('2d');sh.width=1708;sh.height=976;sh.id='sheet';sh.style='position:fixed;left:0;top:0;z-index:99;width:100vw';x.fillStyle='#333';x.fillRect(0,0,1708,976);
const L=[['home',2],['think',2],['act',2.2,{n:3}],['night',2],['ask',.8],['ask',.2,{verb:'删文件',on:'先看电脑',danger:true,hold:.5}],['ask',.8,{verb:'跑测试',on:'npm test',wait:3}],['error',1],['ok',.5],['no',.45],['stop',.25],['stop',1],['talk',.4],['done',.45,{min:3}],['done',2,{min:3}],['done',2,{big:true,min:26}],['boot',.9],['boot',1.8],['boot',3],['off',1],['quota',1],['quota',1,{q:45,week:true}],['focus',1],['focus',1,{m:25,state:'ready'}],['fish',2],['fish',1,{feed:1}],['chase',1],['chase',1,{n:12}]];
const cc=document.createElement('canvas');cc.width=cc.height=240;const c=cc.getContext('2d',{willReadFrequently:true});let out=[];
const clr=()=>{c.setTransform(1,0,0,1,0,0);c.globalAlpha=1;c.globalCompositeOperation='source-over';c.fillStyle='#000';c.fillRect(0,0,240,240)};
L.forEach(([k,t,o],i)=>{clr();UI.S[k](c,t,o||{});x.drawImage(cc,i%7*244+2,Math.floor(i/7)*244+2);
// 越界与点亮面积
let m=0,lit=0;for(let q=0;q<6;q+=.4){clr();UI.S[k](c,t+(['ok','no','stop','done','boot'].includes(k)?0:q),o||{});const d=c.getImageData(0,0,240,240).data;for(let j=0;j<57600;j++){const v=Math.max(d[j*4],d[j*4+1],d[j*4+2]);if(v>70){const X=j%240,Y=j/240|0;m=Math.max(m,10-Math.min(X,Y,239-X,239-Y));if(!q)lit++}}}
out.push(k+':'+(m>0?'越界'+m:'ok')+' '+Math.round(lit/576)+'%')});document.body.append(sh);return out.join(' | ')})()
