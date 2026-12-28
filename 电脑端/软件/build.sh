#!/bin/sh
# 生成 日蚀.app：编译窗口程序，打进 rishi.py、hook.sh 和设置页面。
# SIGN=签名身份 ./build.sh 可以用开发者证书签名，重新生成后不用再次允许"辅助功能"；不写就用临时签名。
set -e; cd "$(dirname "$0")"; A=${OUT:-..}/日蚀.app; python3 ../../设置窗口/源文件/make.py >/dev/null
rm -rf "$A"; mkdir -p "$A/Contents/MacOS" "$A/Contents/Resources"
swiftc -O -swift-version 5 main.swift -o "$A/Contents/MacOS/rishi"
cp ../rishi.py ../hook.sh "$A/Contents/Resources/"; cp ../../设置窗口/设置窗口界面稿.html "$A/Contents/Resources/settings.html"; [ -f icon.icns ] && cp icon.icns "$A/Contents/Resources/"
cat > "$A/Contents/Info.plist" <<P
<?xml version="1.0" encoding="UTF-8"?><plist version="1.0"><dict><key>CFBundleIdentifier</key><string>com.rishi.app</string><key>CFBundleName</key><string>日蚀</string><key>CFBundleExecutable</key><string>rishi</string><key>CFBundleIconFile</key><string>icon</string><key>CFBundlePackageType</key><string>APPL</string><key>CFBundleShortVersionString</key><string>0.2</string><key>CFBundleVersion</key><string>1</string><key>LSMinimumSystemVersion</key><string>13.0</string><key>LSUIElement</key><true/><key>NSHighResolutionCapable</key><true/></dict></plist>
P
codesign --force -s "${SIGN:--}" "$A"
