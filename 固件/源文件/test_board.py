# 实机测试：逐个切画面，读帧率，抓回屏幕内容。用法：python test_board.py <串口> <输出图>（需要 pyserial、pillow）
import sys,time,serial
from PIL import Image
s=serial.Serial(sys.argv[1],115200,timeout=.6); time.sleep(.3); s.read(99999)
def cmd(c,w=.15):
    s.write((c+'\n').encode()); time.sleep(w); return s.read(s.in_waiting or 1).decode('utf8','replace').strip()
def grab():
    s.read(s.in_waiting); s.write(b'grab\n'); b=b''; t=time.time()
    while time.time()-t<3 and not(b'GRAB\r\n' in b and len(b)-b.index(b'GRAB\r\n')-6>=115200): b+=s.read(4096)
    b=b[b.index(b'GRAB\r\n')+6:][:115200]
    if len(b)<115200: return None
    im=Image.new('RGB',(240,240)); im.putdata([((v>>11)*255//31,(v>>5&63)*255//63,(v&31)*255//31) for v in (b[i]|b[i+1]<<8 for i in range(0,115200,2))]); return im
print(cmd('info'))
out=Image.new('RGB',(240*8,480))
for i in range(16):
    cmd(f'shot {i}'); time.sleep({6:1.6,7:2,13:.6,15:1.5}.get(i,1.8)); print(i,cmd('info').split('\n')[-1][:60]); im=grab(); print('  抓图失败' if im is None else '',end=''); im and out.paste(im,(i%8*240,i//8*240))
cmd('shot'); print(cmd('info')); out.save(sys.argv[2])
