#!/bin/zsh
# 重新生成 图片/ 里的动图和画面总览。需要 python3 和 pillow。
set -e; cd "$(dirname "$0")"; T=$(mktemp -d); O=../../图片; c++ -O2 -std=c++17 demo.cpp -o $T/demo; c++ -O2 -std=c++17 sim.cpp -o $T/sim
anim() { $T/demo $1 $2 $3 $4 | python3 -c "
import sys; from PIL import Image; W,F=$2,$4; d=sys.stdin.buffer.read(); n=W*W*3
f=[Image.frombytes('RGB',(W,W),d[i:i+n]) for i in range(0,len(d),n)]; f[0].save('$O/$5.webp',save_all=True,append_images=f[1:],duration=1000//F,loop=0,quality=74,method=4)" }
for a in "1 思考 60" "3 动手 72" "4 请求权限 48" "5 危险操作 75" "7 完成 90" "8 额度 54" "9 番茄钟 60" "10 鱼缸 75" "11 追光 75"; do s=(${=a}); anim $s[1] 300 $s[3] 15 $s[2] & done
anim 100 480 250 15 一次任务 & wait
$T/sim 2>/dev/null > $T/a.ppm; python3 -c "from PIL import Image; Image.open('$T/a.ppm').save('$O/屏幕画面.png',optimize=True)"; rm -r $T; ls -la $O
