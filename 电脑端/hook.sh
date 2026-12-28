#!/bin/sh
# Codex 的钩子：把事件转给日蚀电脑端，再把答复传回去。电脑端没开就什么都不做，Codex 照常自己弹窗。
S="$HOME/.rishi/sock"
[ -S "$S" ] || { cat >/dev/null; exit 0; }
/usr/bin/nc -U "$S" 2>/dev/null | /usr/bin/tr -d '\n'
exit 0
