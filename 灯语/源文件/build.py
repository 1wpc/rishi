import base64; b=lambda f:'data:image/jpeg;base64,'+base64.b64encode(open(f,'rb').read()).decode()
s=open('page.html').read().replace('/*LAMP*/',open('lamp.js').read()).replace('/*LED*/',b('a_led.jpg')).replace('/*ENV*/',b('a_env.jpg')); open('../灯语预览.html','w').write(s); print(len(s)//1024,'KB')
