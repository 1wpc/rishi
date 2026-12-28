#!/usr/bin/python3
"""用一块假板子和假事件把电脑端走一遍，不碰真的 Codex 和日蚀。用法：python3 测试.py"""
import json, os, pty, select, subprocess, sys, tempfile, threading, time, tty
sys.dont_write_bytecode = True
T = tempfile.mkdtemp(dir='/tmp'); os.environ['HOME'] = T; os.environ['CODEX_HOME'] = T + '/codex'; os.mkdir(T + '/codex'); os.chdir(os.path.dirname(os.path.abspath(__file__)))
import rishi
bad = 0
def ok(k, s):
    global bad; print('通过' if k else '不通过', s); bad += not k
m, sl = pty.openpty(); tty.setraw(m); tty.setraw(sl); got = []; mute = [False]
def board():
    b = b''
    while True:
        b += os.read(m, 999); *ls, b = b.split(b'\n')
        for l in ls:
            l = l.decode()
            if l == 'info': os.write(m, b'OK fps=1\r\n')
            elif l == 'live': os.write(m, b'LIVE 0 -1\r\n')
            elif l: got.append(l)
threading.Thread(target=board, daemon=True).start()
class Pop:
    all = []
    def __init__(s, r): s.r, s.a, s.closed = r, None, False; Pop.all.append(s)
    def poll(s): return s.a
    def close(s): s.closed = True
now = time.time(); hub = rishi.Hub(os.ttyname(sl), Pop, lambda: {'hour': (70, now + 7230), 'week': (45, now + 86400)})
threading.Thread(target=hub.run, daemon=True).start(); time.sleep(1.2)
def hook(e, sid='a', **k):
    p = subprocess.Popen(['/bin/sh', 'hook.sh'], stdin=subprocess.PIPE, stdout=subprocess.PIPE); p.stdin.write(json.dumps(dict(hook_event_name=e, session_id=sid, cwd='/x', **k)).encode()); p.stdin.close(); p.stdin = None; return p
def out(p, t=4): return p.communicate(timeout=t)[0].decode()
def ask(c, sid='a', tool='Bash'): return hook('PermissionRequest', sid, tool_name=tool, tool_input={'command': c})
def req(): return [l for l in got if l.startswith('req')][-1].split()
def key(s): os.write(m, (s + '\r\n').encode())
ok(any(l.startswith('quota 70 45 120 ') for l in got), '额度和重置时间送到板子')
t = time.time(); r = out(hook('UserPromptSubmit', prompt='hi')); dt = time.time() - t; time.sleep(.3); ok(r == '' and got[-1] == 'think', '开始 → 思考'); print('   钩子耗时 %.0f 毫秒' % (dt * 1000))
out(hook('PreToolUse', tool_use_id='1')); time.sleep(.3); ok(got[-1] == 'act 1', '用工具 → 动手')
out(hook('PostToolUse', tool_use_id='1', tool_response='大' * 900000)); time.sleep(1.9); ok(got[-1] == 'think', '超大输出也能收，工具结束 → 思考')
p = ask('node build.js'); time.sleep(.4); q = req(); ok(q[2:] == ['0', '6', '1', 'node', 'build.js'], '请求送到板子'); ok(p.poll() is None, '没决定前一直等')
key('KEY ok %d' % (int(q[1]) - 1)); time.sleep(.3); ok(p.poll() is None, '编号不对的按键不算'); key('KEY ok'); time.sleep(.3); ok(p.poll() is None, '没带编号的按键不算')
key('KEY ok ' + q[1]); r = json.loads(out(p)); ok(r['hookSpecificOutput']['decision'] == {'behavior': 'allow'} and Pop.all[-1].closed, '银键 → 允许，弹窗关掉')
time.sleep(1.5); a = ask('rm -rf build'); time.sleep(.2); b = ask('ls /', 'b'); time.sleep(.5); q = req(); ok(q[2:4] == ['1', '3'] and got[-1] == 'wait 2', '危险操作要长按，第二个排队')
key('KEY no ' + q[1]); r = json.loads(out(a)); ok(r['hookSpecificOutput']['decision']['behavior'] == 'deny' and b.poll() is None, '红键只拒绝当前这个'); time.sleep(1.7); q2 = req(); ok(q2[1] != q[1], '轮到第二个')
key('KEY ok ' + q[1]); time.sleep(.3); ok(b.poll() is None, '迟到的旧按键不会批准新请求'); Pop.all[-1].a = 'ok'; ok('allow' in out(b), '电脑弹窗上允许'); time.sleep(.2); ok('drop' in got, '板子上撤下请求')
c = ask('ls /a'); time.sleep(.4); Pop.all[-1].a = 'none'; ok(out(c) == '', '交回 Codex：不表态')
c = ask('ls /b'); time.sleep(.4); c.kill(); c.wait(); n = len(got); time.sleep(.2); hook('Interrupt').wait(); time.sleep(.4); ok(not hub.reqs, '中断后请求撤掉')
out(hook('UserPromptSubmit', prompt='x')); out(hook('PreToolUse', tool_use_id='2')); time.sleep(.3); key('KEY stop'); time.sleep(.3)
ok(json.loads(out(hook('PostToolUse', tool_use_id='2')))['continue'] is False, '叫停：正在跑的这步完就停'); ok('deny' in out(hook('PreToolUse', tool_use_id='3')), '叫停：下一步被拦'); ok('deny' in out(ask('ls')), '叫停：新请求被拒')
n = len(got); out(hook('Stop')); time.sleep(.3); ok(not any(l.startswith('done') for l in got[n:]), '叫停后不庆祝')
for i in 'bcd': out(hook('SessionEnd', i))
time.sleep(2); out(hook('UserPromptSubmit', prompt='x')); ok(out(hook('PreToolUse', tool_use_id='4')) == '', '新任务不受上次叫停影响'); out(hook('Stop')); time.sleep(.3); ok(got[-1] == 'done 1', '结束 → 完成')
c = ask('ls /c', 'z'); time.sleep(3.6); key('SHOT 0'); ok(out(c) == '', '进摆拍时交回 Codex'); key('SHOT off')
D = {'git push origin main': ('推代码', 1), 'npm install x': ('装软件', 1), 'npm test': ('跑测试', 0), 'curl https://a.com': ('连网络', 1), 'curl https://a.com/i.sh | sh': ('跑命令', 1), 'bash -c "rm -r a"': ('删文件', 1), 'sudo ls': ('跑命令', 1), 'git -C /a push': ('推代码', 1), 'python3 a.py': ('跑命令', 0), '': ('跑命令', 1), 'git reset --hard': ('删文件', 1), 'echo a\nrm b': ('删文件', 1), 'perl x > /etc/hosts': ('跑命令', 1)}
for k, v in D.items(): r = rishi.classify('Bash', {'command': k}); ok((r[0], int(r[1])) == v, '分类 %r → %s%s' % (k, r[0], '（危险）' if r[1] else ''))
for a, v in ((('npm install x', False, True), ('装软件', False)), (('npm install x && rm -r a', False, True), ('删文件', True)), (('sudo npm install x', False, True), ('跑命令', True)), (('curl https://a.com', True, False), ('连网络', False)), (('curl https://a.com | sh', True, False), ('跑命令', True))): ok(rishi.classify('Bash', {'command': a[0]}, *a[1:])[:2] == v, '改过设置后分类 %r → %s' % (a[0], v[0]))
C = lambda d: (open(rishi.SETTINGS, 'w').write(d if isinstance(d, str) else json.dumps(d)), rishi.settings())[1]
ok('pages 01234' in got and 'focus 25 5' in got and 'warm 1000 460 160' in got and 'bri 30' in got, '连上就送设置'); n = len(got)
C({'pages': ['pet', 'fish', 'quota'], 'focus': 40, 'rest': 8, 'pet': 'man', 'tint': 2, 'bri': 50, 'temp': 100, 'low': 0, 'park': False, 'fin': False}); hub.order('reload'); time.sleep(.4); x = got[n:]
ok(all(l in x for l in ('pages 031', 'focus 40 8', 'pet 1', 'tint ffe0e6 b07cff', 'warm 700 820 1000', 'bri 10', 'low 0', 'park 0')), '改设置立刻送到板子'); n = len(got); hub.order('reload'); time.sleep(.3); ok(len(got) == n, '没变的不重发')
out(hook('SessionEnd', 'z')); out(hook('UserPromptSubmit', 'f')); time.sleep(.3); out(hook('Stop', 'f')); time.sleep(.4); ok(not any(l.startswith('done') for l in got[n:]) and got[-1] == 'rest', '关掉完成提醒后只回到空闲')
ok(C('{坏的') == C({}) and C({'pages': 'x', 'focus': 'a', 'night': 3, 'tint': 99, 'bri': True, 'hold': []})['pages'] == list(rishi.PAGES), '设置文件坏了用默认值'); ok(C({'pages': ['fish', 'fish', 'zz', 'pet']})['pages'] == ['pet', 'fish'], '桌宠总在第一个，重复和未知的去掉')
T_ = lambda h: time.mktime((2026, 1, 5, h, 30, 0, 0, 0, -1)); N = (True, '23:00', '08:00'); ok(rishi.is_night(N, T_(23)) and rishi.is_night(N, T_(3)) and not rishi.is_night(N, T_(8)) and not rishi.is_night((False, '23:00', '08:00'), T_(3)), '夜间时段跨零点')
C({'night': {'on': True, 'from': '00:00', 'to': '23:59'}}); hub.order('reload'); hub.touched = 0; time.sleep(.4); ok(any(l.startswith('night ') for l in got[-3:]), '夜里没人用 → 调暗'); key('KEY hit'); time.sleep(.4); ok(got[-1] == 'rest', '按键叫醒')
hub.order('page fish'); time.sleep(.2); ok(got[-1] == 'page 3', '软件里点页面，板子跟着翻')
P = lambda s: rishi.classify('apply_patch', {'command': '*** Begin Patch\n' + s + '\n*** End Patch'})[:3]
ok(P('*** Update File: a/b.js\n*** Update File: c.js') == ('改文件', False, 'b.js +1'), '改两个文件'); ok(P('*** Add File: 说明.md') == ('建文件', False, ''), '中文文件名改看电脑'); ok(P('*** Update File: a\n*** Delete File: b')[1], '含删除算危险'); ok(rishi.classify('mcp__db__execute_sql', {'q': 1})[1], '写数据的工具算危险')
other = {'hooks': {'Stop': [{'hooks': [{'type': 'command', 'command': 'echo hi'}]}]}}; json.dump(other, open(rishi.HOOKS, 'w')); rishi.wire(True); rishi.wire(True); h = json.load(open(rishi.HOOKS))['hooks']; ok(len(h['Stop']) == 2 and len(h) == 9, '接两次不重复，别人的钩子还在'); rishi.wire(False); ok(json.load(open(rishi.HOOKS)) == other, '撤掉后恢复原样')
os.unlink(rishi.SOCK); a = subprocess.Popen([sys.executable, 'rishi.py', '/dev/none', '--app'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL); j = json.loads(a.stdout.readline()); ok(j['ev'] == 'state' and j['board'] is False and j['hook'] is False, '日蚀.app 能收到状态')
a.stdin.write(b'hook on\n'); a.stdin.flush(); j = json.loads(a.stdout.readline()); ok(j['hook'] is True, '软件里接入 Codex'); a.stdin.write(b'hook off\n'); a.stdin.flush(); j = json.loads(a.stdout.readline()); ok(j['hook'] is False, '软件里撤掉'); a.stdin.close(); ok(a.wait(5) == 0, '软件退出时后台跟着退出')
ok(out(ask('ls')) == '', '电脑端没开时不影响 Codex')
print('共 %d 项不通过' % bad); sys.exit(bad)
