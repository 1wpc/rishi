#!/bin/zsh
# 编译并烧录：./flash.sh [串口]。用 Arduino IDE 自带的工具，不用另外安装。
cd "$(dirname "$0")/.." && P=${1:-$(ls /dev/cu.usbmodem* | head -1)} && B=${BUILD:-${TMPDIR:-/tmp}/rishi-build}
CLI="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"; F='esp32:esp32:esp32c6:CDCOnBoot=cdc,FlashSize=4M,PartitionScheme=huge_app'
"$CLI" compile -b $F --build-property compiler.optimization_flags=-O2 --build-path $B rishi && "$CLI" upload -b $F -p $P --build-path $B rishi
