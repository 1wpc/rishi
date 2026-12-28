#!/usr/bin/python3
"""日蚀电脑端 v0.2：把 Codex 的真实状态送到日蚀，把两颗键的结果送回 Codex。只用系统自带的 Python。

  python3 rishi.py            运行（板子插着 USB，Ctrl+C 退出）
  python3 rishi.py install    把钩子接进 Codex（之后要在 Codex 里点一次信任）
  python3 rishi.py uninstall  撤掉钩子
  python3 rishi.py --app      由 日蚀.app 启动：设置从标准输入通知，状态写到标准输出（每行一个 JSON）
"""
import glob, json, os, re, select, shutil, signal, socket, subprocess, sys, termios, threading, time

HOME = os.path.expanduser('~'); DIR = os.path.join(HOME, '.rishi'); SOCK = os.path.join(DIR, 'sock')
CODEX = os.environ.get('CODEX_HOME') or os.path.join(HOME, '.codex'); HOOKS = os.path.join(CODEX, 'hooks.json')
WAIT = 570        # 一个请求最多等多久（秒），到点交回 Codex 自己的弹窗
SHOW = {'改文件': 0, '跑测试': 1, '建文件': 2, '删文件': 3, '推代码': 4, '装软件': 5, '跑命令': 6, '连网络': 7, '用工具': 8}   # 和固件的顺序一致
EVENTS = {'UserPromptSubmit': 3, 'PreToolUse': 3, 'PostToolUse': 3, 'PermissionRequest': 600, 'PostModelRequest': 3, 'SubagentStop': 3, 'Stop': 3, 'Interrupt': 2, 'SessionEnd': 2}


APP = '--app' in sys.argv; SETTINGS = os.path.join(DIR, 'settings.json'); HEARD = os.path.join(DIR, 'heard')


def log(*a): print(time.strftime('%H:%M:%S'), *a, flush=True, file=sys.stderr if APP else sys.stdout)
def emit(**k): APP and print(json.dumps(k, ensure_ascii=False), flush=True)


# ---------------- 设置：日蚀.app 写 settings.json，这里只读。读不懂的项用默认值 ----------------
PAGES = ('pet', 'quota', 'focus', 'fish', 'chase'); TINTS = ('fff1dc 8fb4ff', 'c9ffe6 3fa7c9', 'ffe0e6 b07cff', 'f2f4f8 6f7d95')


def settings():
    try: d = json.load(open(SETTINGS, encoding='utf8'))
    except (OSError, ValueError): d = {}
    d = d if isinstance(d, dict) else {}
    num = lambda k, lo, hi, v, o=d: max(lo, min(hi, int(o[k]))) if type(o.get(k)) in (int, float) else v
    yes = lambda k, v=True, o=d: o[k] if type(o.get(k)) is bool else v
    pg = d.get('pages') if isinstance(d.get('pages'), list) else list(PAGES); pg = [p for i, p in enumerate(pg) if p in PAGES[1:] and p not in pg[:i]]
    n = d.get('night') if isinstance(d.get('night'), dict) else {}; hm = lambda k, v: n[k] if re.fullmatch(r'([01]\d|2[0-3]):[0-5]\d', str(n.get(k))) else v
    h = d.get('hold') if isinstance(d.get('hold'), dict) else {}
    return {'pages': ['pet'] + pg, 'pet': int(d.get('pet') == 'man'), 'tint': num('tint', 0, 3, 0), 'focus': num('focus', 5, 90, 25), 'rest': num('rest', 1, 30, 5), 'bri': num('bri', 10, 100, 100), 'temp': num('temp', 0, 100, 0),
            'low': num('low', 0, 90, 20), 'fin': yes('fin'), 'park': yes('park'), 'night': (yes('on', True, n), hm('from', '23:00'), hm('to', '08:00')), 'install': yes('install', True, h), 'net': yes('net', True, h)}


def config(c):
    """要送到板子的设置，板子自己会记住"""
    k = c['temp'] / 100; w = [round(1000 * (a + (b - a) * k)) for a, b in zip((1, .46, .16), (.7, .82, 1))]
    return ['pages ' + ''.join(str(PAGES.index(p)) for p in c['pages']), 'focus %d %d' % (c['focus'], c['rest']), 'pet %d' % c['pet'], 'tint ' + TINTS[c['tint']],
            'warm %d %d %d' % tuple(w), 'bri %d' % max(1, round(30 * (c['bri'] / 100) ** 1.6)), 'low %d' % c['low'], 'park %d' % c['park']]


def is_night(n, t): t = time.strftime('%H:%M', time.localtime(t)); return n[0] and n[1] != n[2] and ((n[1] <= t < n[2]) if n[1] < n[2] else (t >= n[1] or t < n[2]))


# ---------------- 判断请求是什么、危不危险 ----------------
DANGER = [
    ('删文件', r'\b(rm|rmdir|unlink|shred|srm|trash)\b|\bfind\b.*-(delete|exec)|\bgit\s+(\S+\s+)*(clean|reset|checkout|restore)\b|\brmtree\b|\bos\.remove\b|\bdrop\s+(table|database)\b|\btruncate\b|\bdelete\s+from\b'),
    ('推代码', r'\bgit\s+(\S+\s+)*push\b|\bgh\s+(pr|release|repo|api|workflow|secret)\b|\b(npm|pnpm|yarn|cargo|twine)\s+(publish|upload)\b|\b(vercel|netlify|wrangler|fly|kubectl|terraform|docker\s+push|aws|gcloud)\b'),
    ('装软件', r'\b(npm|pnpm|yarn|bun|pip3?|uv|brew|gem|cargo|go|apt|apt-get|conda|poetry)\s+(\S+\s+)*(install|add|i|uninstall|remove|upgrade|update|get|sync)\b|\bnpx\b|\buvx\b'),
    ('跑命令', r'\b(sudo|su|doas|dd|mkfs\S*|diskutil|chmod|chown|kill|killall|pkill|launchctl|defaults|crontab|security|osascript|eval|ssh|scp|rsync|shutdown|reboot)\b|\|\s*(\S*/)?(ba|z|da)?sh\b|\|\s*(python|perl|ruby|node)|\b(curl|wget)\b.*(-[dFTX]\b|--data|--upload|--request|--form)|--force\b|--no-verify\b|>\s*(/|~|\$HOME)'),
]


def ascii_name(s):
    s = ' '.join(s.split()); return s[:40] if s and all(32 <= ord(c) < 127 for c in s) else ''


def classify(tool, inp, install=True, net=True):
    """返回 (动作, 危险?, 屏幕上的短文字, 弹窗里的完整内容)。install / net：装软件、连网络算不算危险"""
    inp = inp if isinstance(inp, dict) else {'input': inp}
    cmd = inp.get('command', ''); cmd = ' '.join(map(str, cmd)) if isinstance(cmd, list) else str(cmd or '')
    if tool == 'apply_patch' or '*** Begin Patch' in cmd:
        ops = re.findall(r'^\*\*\* (Add|Update|Delete) File: (.+)$', cmd, re.M); kinds = {o for o, _ in ops}
        name = os.path.basename(ops[0][1].strip()) if ops else ''; short = ascii_name(name + (' +%d' % (len(ops) - 1) if len(ops) > 1 else ''))
        head = '\n'.join({'Add': '新建 ', 'Update': '修改 ', 'Delete': '删除 '}[o] + p for o, p in ops)
        if 'Delete' in kinds: return '删文件', True, short, head + '\n\n' + cmd
        return ('建文件' if kinds == {'Add'} else '改文件'), not ops, short, (head + '\n\n' + cmd).strip()
    if tool == 'Bash' or cmd:
        for verb, rx in DANGER:
            if (install or verb != '装软件') and re.search(rx, cmd, re.I | re.S): return verb, True, ascii_name(cmd), cmd
        if re.search(r'\b(pytest|jest|vitest|ctest|(npm|pnpm|yarn|bun|cargo|go|swift|make)\s+(run\s+)?test)\b', cmd): return '跑测试', False, ascii_name(cmd), cmd
        if re.search(r'\b(curl|wget|ping|dig|git\s+(clone|fetch|pull))\b|https?://', cmd): return '连网络', net, ascii_name(cmd), cmd
        if re.search(DANGER[2][1], cmd, re.I | re.S): return '装软件', False, ascii_name(cmd), cmd
        return '跑命令', not cmd.strip(), ascii_name(cmd), cmd
    full = json.dumps(inp, ensure_ascii=False, indent=1); name = str(tool or '')
    risky = bool(re.search(r'delete|remove|drop|send|publish|deploy|pay|purchase|merge|push|write|create|update|execute|sql', name, re.I))
    return '用工具', risky or not name, ascii_name(name.split('__')[-1]), name + '\n' + full


# ---------------- 电脑上的弹窗：看完整内容，也能直接点 ----------------
POP = '''on run a
set r to display dialog (item 2 of a) with title (item 1 of a) buttons {"回 Codex 处理", "拒绝", "允许"} with icon caution giving up after (item 3 of a as integer)
if gave up of r then return "none"
return button returned of r
end run'''


class Popup:
    def __init__(s, req):
        body = req['full']; cut = len(body) > 1400
        text = '%s\n位置：%s\n%s\n\n%s%s\n\n%s' % (req['verb'], req['cwd'], req['why'], body[:1400], '\n……内容太长，后面没显示，建议回 Codex 看完再决定' if cut else '',
                                             '日蚀：按住银键 1 秒同意，红键拒绝' if req['danger'] else '日蚀：银键同意，红键拒绝')
        s.p = subprocess.Popen(['/usr/bin/osascript', '-e', POP, 'Codex 请求权限' + ('（危险操作）' if req['danger'] else ''), text, str(WAIT)], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL)

    def poll(s):
        if s.p.poll() is None: return None
        return {'允许': 'ok', '拒绝': 'no'}.get(s.p.stdout.read().decode('utf8', 'replace').strip(), 'none')

    def close(s):
        if s.p.poll() is None: s.p.terminate()
        s.p.wait(); s.p.stdout.close()


# ---------------- 板子 ----------------
class Board:
    def __init__(s, port=None): s.want, s.fd, s.buf, s.seen, s.tried, s.fw = port, None, b'', 0, 0, ''

    def open(s):
        """插上了就连；只认会回答 info 的那块"""
        if s.fd is not None or time.time() - s.tried < 2: return False
        s.tried = time.time()
        for path in [s.want] if s.want else sorted(glob.glob('/dev/cu.usbmodem*')):
            fd = None
            try:
                fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK); t = termios.tcgetattr(fd)
                t[0] = t[1] = t[3] = 0; t[2] = termios.CS8 | termios.CREAD | termios.CLOCAL; t[4] = t[5] = termios.B115200; termios.tcsetattr(fd, termios.TCSANOW, t)
                time.sleep(.2); termios.tcflush(fd, termios.TCIFLUSH); os.write(fd, b'\ninfo\n'); got = b''; end = time.time() + 1.2
                while time.time() < end and b'\n' not in got.partition(b'OK fps=')[2]:
                    if select.select([fd], [], [], .1)[0]: got += os.read(fd, 4096)
                if b'OK fps=' in got: s.fw = (re.findall(rb' fw=(\S+)', got) or [b''])[-1].decode('ascii', 'ignore'); s.fd, s.buf, s.seen = fd, b'', time.time(); log('已连上日蚀', path); return True
            except (OSError, termios.error): pass
            if fd is not None: os.close(fd)
        return False

    def lost(s):
        if s.fd is not None: log('日蚀断开了，等它插回来')
        voice('up')                                                   # 按着的时候拔线，也要松开
        try: os.close(s.fd)
        except (OSError, TypeError): pass
        s.fd = None

    def send(s, line):
        if s.fd is None: return
        try: os.write(s.fd, line.encode('ascii', 'ignore') + b'\n')
        except BlockingIOError: pass
        except OSError: s.lost()

    def read(s):
        try: d = os.read(s.fd, 4096)
        except BlockingIOError: return []
        except OSError: d = b''
        if not d: s.lost(); return []
        s.seen = time.time(); *ls, s.buf = (s.buf + d).split(b'\n'); return [l.decode('utf8', 'replace').strip() for l in ls]


# ---------------- 额度：用 Codex 官方接口读，不碰登录凭据 ----------------
def codex_bin():
    for p in ('/Applications/ChatGPT.app/Contents/Resources/codex-cli/CodexCLI.app/Contents/MacOS/codex', '/Applications/Codex.app/Contents/Resources/codex', shutil.which('codex') or ''):
        if p and os.path.exists(p): return p


def read_quota():
    exe = codex_bin()
    if not exe: return None
    p = subprocess.Popen([exe, 'app-server'], stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, cwd=HOME); t = threading.Timer(30, p.kill); t.start()
    try:
        for o in ({'id': 0, 'method': 'initialize', 'params': {'clientInfo': {'name': 'rishi', 'title': 'rishi', 'version': '0.1'}}}, {'method': 'initialized'}, {'id': 1, 'method': 'account/rateLimits/read'}):
            p.stdin.write(json.dumps(o).encode() + b'\n')
        p.stdin.flush()
        for l in p.stdout:
            d = json.loads(l)
            if d.get('id') == 1:
                r = (d.get('result') or {}).get('rateLimits') or {}; w = [x for x in (r.get('primary'), r.get('secondary')) if x]
                return {('week' if (x.get('windowDurationMins') or 0) > 1440 else 'hour'): (max(0, min(100, 100 - int(x['usedPercent']))), x.get('resetsAt') or 0) for x in w}
    except (OSError, ValueError, KeyError, TypeError): return None
    finally: t.cancel(); p.kill(); p.wait(); p.stdin.close(); p.stdout.close()


# ---------------- 语音键：交给 日蚀语音键.app 去按快捷键 ----------------
def voice(what):
    if APP: emit(ev='voice', down=what == 'down'); return ''
    c = socket.socket(socket.AF_UNIX); c.settimeout(.5)
    try: c.connect(os.path.join(DIR, 'voice.sock')); c.sendall(what.encode()); return c.recv(200).decode('utf8', 'replace').strip()
    except OSError: return ''
    finally: c.close()


# ---------------- 主体 ----------------
class Hub:
    def __init__(s, port=None, popup=Popup, quota=read_quota):
        s.board, s.Popup, s.quota_fn = Board(port), popup, quota
        s.sess = {}; s.reqs = []; s.cur = None; s.conns = {}; s.rid = int(time.time()) % 9000; s.last = None; s.hold = 0; s.shot = False; s.beat = 0; s.q = None; s.qAt = 0; s.qSent = None; s.qBusy = False
        s.cfg = settings(); s.sent = []; s.touched = time.time(); s.told = None; s.inp = b''

    # --- 事件 ---
    def session(s, d):
        return s.sess.setdefault(d.get('session_id') or '?', {'t0': time.time(), 'tools': set(), 'stop': False, 'toolEnd': 0, 'err': 0, 'busy': True})

    def event(s, c, d):
        """返回要写回钩子的内容；None 表示先不回（等按键）"""
        e = d.get('hook_event_name'); sid = d.get('session_id') or '?'; now = s.touched = time.time()
        if not os.path.exists(HEARD): open(HEARD, 'w').close()
        if e in ('Stop', 'Interrupt', 'SessionEnd'):
            x = s.sess.pop(sid, None); s.release(sid)
            if x and e == 'Stop' and not x['stop']: s.done(max(1, round((now - x['t0']) / 60)))
            log({'Stop': '这一轮结束', 'Interrupt': '在 Codex 里中断了', 'SessionEnd': '会话关闭'}[e]); return ''
        if e == 'SubagentStop': s.sess.pop(d.get('agent_id'), None); return ''
        if e == 'UserPromptSubmit': s.sess.pop(sid, None); s.release(sid); log('收到新任务')
        x = s.session(d); x['seen'] = now
        if e != 'PostModelRequest': x['err'] = 0
        if e == 'PostModelRequest': x['err'] = now if d.get('error') else 0
        elif e == 'PreToolUse':
            if x['stop']: return json.dumps({'hookSpecificOutput': {'hookEventName': e, 'permissionDecision': 'deny', 'permissionDecisionReason': '用户按下了叫停键。不要再调用任何工具，也不要换别的办法，马上结束这一轮，等用户说话。'}}, ensure_ascii=False)
            x['tools'].add(d.get('tool_use_id'))
        elif e == 'PostToolUse':
            x['tools'].discard(d.get('tool_use_id')); x['toolEnd'] = now
            if x['stop']: return json.dumps({'continue': False, 'stopReason': '用户在日蚀上叫停'}, ensure_ascii=False)
        elif e == 'PermissionRequest':
            if x['stop']: return s.verdict('nostop')
            if s.board.fd is None or s.shot: return ''            # 板子不在，交给 Codex 自己弹窗
            inp = d.get('tool_input'); verb, danger, short, full = classify(d.get('tool_name'), inp, s.cfg['install'], s.cfg['net']); s.rid += 1
            why = (inp.get('description') if isinstance(inp, dict) else None) or ''
            s.reqs.append({'id': s.rid, 'c': c, 'sid': sid, 'verb': verb, 'danger': danger or len(full) > 1400, 'short': short, 'full': full, 'why': why, 'cwd': d.get('cwd') or '', 't': now})
            log('请求权限：%s%s' % (verb, '（危险）' if danger else '')); return None
        return ''

    @staticmethod
    def verdict(r):
        if r == 'ok': x = {'behavior': 'allow'}
        elif r == 'no': x = {'behavior': 'deny', 'message': '用户拒绝了这个操作。'}
        elif r == 'nostop': x = {'behavior': 'deny', 'message': '用户拒绝并叫停。不要再调用任何工具，马上结束这一轮，等用户说话。'}
        else: return ''
        return json.dumps({'hookSpecificOutput': {'hookEventName': 'PermissionRequest', 'decision': x}}, ensure_ascii=False)

    def reply(s, c, text):
        s.conns.pop(c, None)
        try: c.setblocking(True); c.settimeout(2); c.sendall(text.encode())
        except OSError: pass
        c.close()

    def settle(s, r, how, key=False):
        """一个请求有了结果"""
        if r not in s.reqs: return
        s.reqs.remove(r); s.reply(r['c'], s.verdict(how)); log('  →', {'ok': '允许', 'no': '拒绝', 'nostop': '拒绝并叫停'}.get(how, '交回 Codex'), '（按键）' if key else '')
        if how == 'nostop' and r['sid'] in s.sess: s.sess[r['sid']]['stop'] = True
        if s.cur is r:
            r['pop'].close(); s.cur = None; s.last = None; s.hold = time.time() + (1.3 if key else 0)
            if not key: s.board.send('drop')

    def release(s, sid):
        for r in [r for r in s.reqs if r['sid'] == sid]: s.settle(r, 'none')

    def done(s, mins):
        s.qAt = min(s.qAt, time.time() - 240)
        if s.shot or s.reqs: return
        if not s.cfg['fin']: s.last = None; return
        s.board.send('done %d' % mins); s.hold = time.time() + (5.2 if mins >= 10 else 3.2); s.last = 'rest'

    def key(s, l):
        p = l.split(); k = p[1] if len(p) > 1 else ''; n = int(p[2]) if len(p) > 2 and p[2].isdigit() else None
        if p[0] == 'SHOT': s.shot = p[1] != 'off'; s.last = None; [s.settle(r, 'none') for r in list(s.reqs)] if s.shot else None; return
        if p[0] == 'LIVE':
            s.shot = len(p) > 2 and p[2] != '-1'
            if k == '1': s.last = s.qSent = None; s.sent = []; s.cur and s.show(s.cur)      # 板子重启过，重新送一遍
            return
        if p[0] != 'KEY': return
        s.touched = time.time()
        if k in ('ok', 'no', 'nostop'):
            if s.cur and n == s.cur['id']: s.settle(s.cur, k, True)
        elif k == 'stop':
            for x in s.sess.values(): x['stop'] = True
            s.last = 'rest'; s.hold = time.time() + 1.7; log('叫停：下一步操作会被拦下')
        elif k == 'talk1': log('语音键按下', voice('down') or '（日蚀语音键没开）')
        elif k == 'talk0': log('语音键松开', voice('up')); s.last = None; s.hold = time.time() + .3

    # --- 送到板子 ---
    def show(s, r): s.board.send('req %d %d %d %d %s' % (r['id'], r['danger'], SHOW[r['verb']], len(s.reqs), r['short'] or ' '))

    def state(s, now):
        n = act = 0
        for x in s.sess.values():
            if x['stop']: continue
            n += 1; act += bool(x['tools']) or now - x['toolEnd'] < 1.5
        return 'act %d' % min(n, 3) if act else 'think' if n else 'rest'

    def tick(s):
        now = time.time()
        for sid, x in list(s.sess.items()):
            if x['err'] and now - x['err'] > 15 and not s.reqs: s.sess.pop(sid); s.board.send('err'); s.last = 'rest'; log('Codex 出错了')
            elif now - x.get('seen', now) > (7200 if x['tools'] else 1800) and not any(r['sid'] == sid for r in s.reqs): s.sess.pop(sid)
        for r in list(s.reqs):
            if now - r['t'] > WAIT: s.settle(r, 'none'); continue
            if now - r.get('ping', r['t']) > 3:                       # 钩子进程没了（会话被关）就撤掉
                r['ping'] = now
                try: r['c'].send(b'\n')
                except BlockingIOError: pass
                except OSError: s.settle(r, 'none')
        if s.board.fd is None:
            for r in list(s.reqs): s.settle(r, 'none')
            if s.board.open(): s.last = s.qSent = None; s.beat = 0; s.sent = []
        if s.board.fd is None: return
        if now - s.beat > 3: s.beat = now; s.board.send('live')
        if now - s.board.seen > 12: s.board.lost(); return
        want = config(s.cfg)
        if want != s.sent: [s.board.send(l) for l in want if l not in s.sent]; s.sent = want
        if s.cur:
            a = s.cur['pop'].poll()
            if a: s.settle(s.cur, a)
            elif s.cur['n'] != len(s.reqs): s.cur['n'] = len(s.reqs); s.board.send('wait %d' % len(s.reqs))
        if not s.cur and s.reqs and now > s.hold: r = s.cur = s.reqs[0]; r['n'] = len(s.reqs); s.show(r); r['pop'] = s.Popup(r)
        if not s.cur and not s.shot and now > s.hold:
            w = s.state(now)
            if w == 'rest' and now - s.touched > 300 and is_night(s.cfg['night'], now): w = time.strftime('night %H:%M')
            if w != s.last: s.last = w; s.board.send(w)
        s.quota(now)

    def quota(s, now):
        if now - s.qAt > 300 and not s.qBusy:
            s.qAt = now; s.qBusy = True
            def run():
                try: s.q = s.quota_fn() or s.q
                finally: s.qBusy = False
            threading.Thread(target=run, daemon=True).start()
        if not s.q: return
        h = s.q.get('hour') or s.q.get('week') or (0, 0); w = s.q.get('week') or h
        m = 'quota %d %d %d %d' % (h[0], w[0], max(0, (h[1] - now) // 60), time.localtime(w[1] or now).tm_wday)
        if m != s.qSent: s.qSent = m; s.board.send(m)

    # --- 日蚀.app ---
    def tell(s):
        q = {k: [v[0], int(v[1] or 0)] for k, v in (s.q or {}).items()}; r = s.cur
        m = {'ev': 'state', 'board': s.board.fd is not None, 'fw': s.board.fw, 'ai': s.state(time.time()), 'ask': {'verb': r['verb'], 'danger': r['danger'], 'n': len(s.reqs), 'obj': r['short']} if r else None, 'quota': q, 'hook': wired(), 'heard': os.path.exists(HEARD), 'codex': bool(codex_bin())}
        if m != s.told: s.told = m; emit(**m)

    def order(s, l):
        p = l.split()
        if p[:1] == ['reload']: s.cfg = settings(); s.touched = time.time()
        elif p[:1] == ['page'] and len(p) == 2 and p[1] in PAGES and not s.shot and not s.cur and s.board.fd is not None: s.board.send('page %d' % PAGES.index(p[1]))
        elif p[:1] == ['hook']:
            try: wire(p[1:] == ['on'])
            except (OSError, ValueError) as e: emit(ev='error', text='改不了 Codex 的钩子设置：%s' % e)
        elif p[:1] == ['tell']: s.told = None

    # --- 循环 ---
    def run(s):
        os.makedirs(DIR, mode=0o700, exist_ok=True); os.chmod(DIR, 0o700)
        if os.path.exists(SOCK):
            t = socket.socket(socket.AF_UNIX)
            try: t.connect(SOCK); emit(ev='busy'); sys.exit('日蚀电脑端已经在运行了')
            except OSError: os.unlink(SOCK)
            finally: t.close()
        srv = socket.socket(socket.AF_UNIX); srv.bind(SOCK); os.chmod(SOCK, 0o600); srv.listen(32); srv.setblocking(False); log('日蚀电脑端启动，等 Codex 的消息。Ctrl+C 退出')
        t0 = 0
        try:
            while True:
                rd = ([0] if APP else []) + [srv, *[c for c, b in s.conns.items() if b is not None]] + ([s.board.fd] if s.board.fd is not None else [])
                for f in select.select(rd, [], [], .1)[0]:
                    if f == 0 and APP:
                        d = os.read(0, 4096)
                        if not d: raise KeyboardInterrupt                 # 日蚀.app 退出了
                        *ls, s.inp = (s.inp + d).split(b'\n'); [s.order(l.decode('utf8', 'replace')) for l in ls]
                    elif f is srv: c, _ = srv.accept(); c.setblocking(False); s.conns[c] = b''
                    elif f == s.board.fd:
                        for l in s.board.read():
                            if l: s.key(l)
                    elif f in s.conns: s.feed(f)
                s.tick()
                if APP and time.time() - t0 > .4: t0 = time.time(); s.tell()
        except KeyboardInterrupt: pass
        finally:
            for r in list(s.reqs): s.settle(r, 'none')
            voice('up'); s.board.send('bye'); srv.close(); os.path.exists(SOCK) and os.unlink(SOCK); log('已退出')

    def feed(s, c):
        try: d = c.recv(1 << 20)
        except BlockingIOError: return
        except OSError: d = b''
        s.conns[c] += d
        if d and not (len(d) < 1 << 20 and s.conns[c].rstrip().endswith(b'}')): return
        try: o = json.loads(s.conns[c]); assert isinstance(o, dict)
        except (ValueError, AssertionError):
            if not d or len(s.conns[c]) > 1 << 26: s.reply(c, '')
            return
        try: r = s.event(c, o)
        except Exception as e: log('处理事件出错：', type(e).__name__, e); r = ''
        if r is None: s.conns[c] = None
        else: s.reply(c, r)


# ---------------- 接入 / 撤掉 ----------------
def wired():
    try: return 'hook.sh' in open(HOOKS, encoding='utf8').read() and os.path.exists(os.path.join(DIR, 'hook.sh'))
    except (OSError, ValueError): return False


def wire(on):
    dst = os.path.join(DIR, 'hook.sh'); cmd = '/bin/sh "%s"' % dst; data = {}
    if os.path.exists(HOOKS):
        data = json.load(open(HOOKS, encoding='utf8')); shutil.copy2(HOOKS, HOOKS + '.日蚀备份')
    h = data.setdefault('hooks', {})
    for e in list(h):                                                 # 只动自己的，别人的钩子原样保留
        for g in h[e]: g['hooks'] = [k for k in g.get('hooks', []) if k.get('command') != cmd]
        h[e] = [g for g in h[e] if g['hooks']]
        if not h[e]: del h[e]
    if on:
        os.makedirs(DIR, mode=0o700, exist_ok=True); shutil.copyfile(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'hook.sh'), dst); os.chmod(dst, 0o700)
        for e, t in EVENTS.items():
            k = {'type': 'command', 'command': cmd, 'timeout': t}
            if e == 'PermissionRequest': k['statusMessage'] = '等你在日蚀或弹窗上决定'
            h.setdefault(e, []).append({'hooks': [k]})
    if h or len(data) > 1: open(HOOKS, 'w', encoding='utf8').write(json.dumps(data, ensure_ascii=False, indent=2) + '\n')
    elif os.path.exists(HOOKS): os.unlink(HOOKS)
    if not on and os.path.exists(HEARD): os.unlink(HEARD)
    log('已接入 Codex。下一步：打开 Codex 的 设置 > 钩子（Hooks），信任日蚀的钩子。' if on else '已从 Codex 撤掉。')


if __name__ == '__main__':
    a = sys.argv[1:]
    if a[:1] == ['install']: wire(True)
    elif a[:1] == ['uninstall']: wire(False)
    else:
        signal.signal(signal.SIGTERM, lambda *_: (_ for _ in ()).throw(KeyboardInterrupt())); signal.signal(signal.SIGHUP, signal.getsignal(signal.SIGTERM))
        Hub(next((x for x in a if x != '--app'), None)).run()
