// 日蚀.app：菜单栏常驻 + 设置窗口 + 语音键。和板子、Codex 打交道的是 rishi.py，这里启动它，把设置告诉它，再把状态显示出来。
import Cocoa
import CoreAudio
import ServiceManagement
import WebKit
signal(SIGPIPE, SIG_IGN)
let dir = NSHomeDirectory() + "/.rishi", file = dir + "/settings.json"
typealias J = [String: Any]
func json(_ o: Any) -> String { (try? JSONSerialization.data(withJSONObject: o, options: [.sortedKeys])).map { String(decoding: $0, as: UTF8.self) } ?? "null" }
func readJSON(_ p: String) -> J? { FileManager.default.contents(atPath: p).flatMap { try? JSONSerialization.jsonObject(with: $0) as? J } }

// ---------------- 语音键：只按设置好的那一个快捷键 ----------------
func micOn() -> Bool {
  var id = AudioDeviceID(0), n = UInt32(4); var a = AudioObjectPropertyAddress(mSelector: kAudioHardwarePropertyDefaultInputDevice, mScope: kAudioObjectPropertyScopeGlobal, mElement: 0)
  AudioObjectGetPropertyData(AudioObjectID(kAudioObjectSystemObject), &a, 0, nil, &n, &id)
  var r = UInt32(0); n = 4; a.mSelector = kAudioDevicePropertyDeviceIsRunningSomewhere; AudioObjectGetPropertyData(id, &a, 0, nil, &n, &r); return r != 0
}
struct Key { var code: UInt16, flags: UInt64, toggle: Bool, send: Bool }
final class Voice {
  var held: Key?, gen = 0, front: pid_t = 0
  func post(_ c: Key, _ down: Bool) {
    let mod = (54...63).contains(c.code); guard let e = CGEvent(keyboardEventSource: CGEventSource(stateID: .hidSystemState), virtualKey: c.code, keyDown: down) else { return }
    if mod { e.type = .flagsChanged }; e.flags = CGEventFlags(rawValue: mod && !down ? 0 : c.flags); e.post(tap: .cghidEventTap)
  }
  func tap(_ c: Key) { post(c, true); usleep(60_000); post(c, false) }
  func down(_ c: Key) {
    up(false); held = c; gen += 1; let g = gen; front = NSWorkspace.shared.frontmostApplication?.processIdentifier ?? 0; c.toggle ? tap(c) : post(c, true)
    DispatchQueue.main.asyncAfter(deadline: .now() + 90) { if self.gen == g { self.up(false) } }                     // 最多按 90 秒，防止卡住
  }
  func up(_ maySend: Bool = true) {
    guard let c = held else { return }; held = nil; c.toggle ? tap(c) : post(c, false); if c.send && maySend { gen += 1; wait(gen, 40, micOn()) }
  }
  // 自动发送：等麦克风关掉（文字已经出来）再按回车。中途换了窗口、又开始说话、或等了 8 秒麦克风还开着，就不发
  func wait(_ g: Int, _ left: Int, _ heard: Bool) {
    DispatchQueue.main.asyncAfter(deadline: .now() + 0.2) {
      guard g == self.gen, self.held == nil, left > 0, heard else { return }
      if micOn() { return self.wait(g, left - 1, true) }
      DispatchQueue.main.asyncAfter(deadline: .now() + 0.5) { if g == self.gen, self.held == nil, NSWorkspace.shared.frontmostApplication?.processIdentifier == self.front { self.tap(Key(code: 36, flags: 0, toggle: false, send: false)) } }
    }
  }
}

// ---------------- 录快捷键 ----------------
let MODS: [UInt16: String] = [54: "右 Command", 55: "左 Command", 56: "左 Shift", 60: "右 Shift", 58: "左 Option", 61: "右 Option", 59: "左 Control", 62: "右 Control", 63: "Fn"]
let NAMES: [UInt16: String] = [49: "空格", 36: "回车", 48: "Tab", 51: "删除", 123: "←", 124: "→", 125: "↓", 126: "↑", 122: "F1", 120: "F2", 99: "F3", 118: "F4", 96: "F5", 97: "F6", 98: "F7", 100: "F8", 101: "F9", 109: "F10", 103: "F11", 111: "F12", 105: "F13", 107: "F14", 113: "F15"]
final class Recorder {
  var mon: Any?, mod: (UInt16, UInt64)?
  func stop() { if let m = mon { NSEvent.removeMonitor(m) }; mon = nil; mod = nil }
  func start(_ done: @escaping (J) -> Void) {
    stop(); mon = NSEvent.addLocalMonitorForEvents(matching: [.keyDown, .flagsChanged]) { e in
      let raw = UInt64(e.modifierFlags.rawValue) & 0xFFFEFF, f = e.modifierFlags
      if e.type == .flagsChanged {
        guard let n = MODS[e.keyCode] else { return nil }
        if f.intersection([.command, .option, .control, .shift, .function]).isEmpty { if let m = self.mod, m.0 == e.keyCode { self.stop(); done(["key": Int(m.0), "flags": String(m.1, radix: 16), "name": n]) } } else { self.mod = self.mod == nil ? (e.keyCode, raw) : (0, 0) }
        return nil
      }
      if e.keyCode == 53 { self.stop(); done(["cancel": true]); return nil }
      let name = NAMES[e.keyCode] ?? (e.charactersIgnoringModifiers ?? "").uppercased(), isF = name.hasPrefix("F") && name.count > 1
      var p: [String] = []; if f.contains(.control) { p.append("Control") }; if f.contains(.option) { p.append("Option") }; if f.contains(.shift) { p.append("Shift") }; if f.contains(.command) { p.append("Command") }
      if name.isEmpty || !(isF || f.contains(.control) || f.contains(.option) || f.contains(.command)) { self.mod = nil; done(["bad": true]); return nil }
      self.stop(); done(["key": Int(e.keyCode), "flags": String(raw, radix: 16), "name": (p + [name]).joined(separator: " + ")]); return nil
    }
  }
}

// ---------------- 主体 ----------------
// 网页铺满整个窗口，会吃掉标题栏的鼠标事件；顶上盖一条透明的，专门用来拖窗口
final class DragBar: NSView {
  weak var below: NSView?
  override func acceptsFirstMouse(for e: NSEvent?) -> Bool { true }
  override func mouseDown(with e: NSEvent) {
    guard e.clickCount == 2 else { window?.performDrag(with: e); return }
    switch UserDefaults.standard.string(forKey: "AppleActionOnDoubleClick") { case "Minimize": window?.performMiniaturize(nil); case "None": break; default: window?.performZoom(nil) }
  }
  override func scrollWheel(with e: NSEvent) { below?.scrollWheel(with: e) }
}

final class App: NSObject, NSApplicationDelegate, WKScriptMessageHandler, WKNavigationDelegate, NSWindowDelegate, NSMenuDelegate {
  var win: NSWindow!, web: WKWebView!, item: NSStatusItem!, child: Process?, pipe: FileHandle?, buf = Data(), state: J = [:], set: J = [:], ready = false, trusted = false, quitting = false, error = ""
  let voice = Voice(), rec = Recorder(), res = Bundle.main.resourcePath!; var log: FileHandle?

  func applicationDidFinishLaunching(_ n: Notification) {
    if let other = NSRunningApplication.runningApplications(withBundleIdentifier: Bundle.main.bundleIdentifier ?? "").first(where: { $0 != .current }) { other.activate(); quitting = true; NSApp.terminate(nil); return }
    try? FileManager.default.createDirectory(atPath: dir, withIntermediateDirectories: true, attributes: [.posixPermissions: 0o700])
    set = readJSON(file) ?? [:]
    if set.isEmpty, let v = readJSON(dir + "/voice.json"), let k = v["key"] as? Int, let f = v["flags"] as? String { set = ["voice": ["src": "ime", "ime": ["key": k, "flags": f, "mode": v["mode"] as? String ?? "hold", "name": MODS[UInt16(k)] ?? "已设置"]]]; save() }   // 沿用测试版的快捷键
    let lp = NSHomeDirectory() + "/Library/Logs/日蚀.log"; FileManager.default.createFile(atPath: lp, contents: nil); log = FileHandle(forWritingAtPath: lp)
    menus(); window(); start(); trusted = AXIsProcessTrusted()
    Timer.scheduledTimer(withTimeInterval: 1.5, repeats: true) { _ in let t = AXIsProcessTrusted(); if t != self.trusted { self.trusted = t; self.info() } }
    if !CommandLine.arguments.contains("--quiet") && !launchedAtLogin() { open() }
  }
  func launchedAtLogin() -> Bool { let e = NSAppleEventManager.shared().currentAppleEvent; return e?.eventID == kAEOpenApplication && e?.paramDescriptor(forKeyword: keyAEPropData)?.enumCodeValue == keyAELaunchedAsLogInItem }
  func applicationShouldHandleReopen(_ a: NSApplication, hasVisibleWindows: Bool) -> Bool { open(); return false }
  func applicationShouldTerminateAfterLastWindowClosed(_ a: NSApplication) -> Bool { false }
  func applicationWillTerminate(_ n: Notification) { quitting = true; voice.up(false); try? pipe?.close(); let c = child; let end = Date() + 3; while c?.isRunning == true && Date() < end { usleep(50_000) }; if c?.isRunning == true { c?.terminate() } }

  // --- 菜单栏和窗口 ---
  func menus() {
    item = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
    let im = NSImage(size: NSSize(width: 18, height: 18), flipped: false) { _ in let p = NSBezierPath(); p.appendArc(withCenter: NSPoint(x: 9, y: 9), radius: 6, startAngle: -45, endAngle: 225); p.lineWidth = 2.2; p.lineCapStyle = .round; NSColor.black.setStroke(); p.stroke(); return true }
    im.isTemplate = true; item.button?.image = im; item.button?.imagePosition = .imageLeading; let m = NSMenu(); m.delegate = self; item.menu = m
    let bar = NSMenu(); func sub(_ t: String, _ it: [(String, Selector, String)]) { let i = NSMenuItem(), s = NSMenu(title: t); for x in it { s.addItem(withTitle: x.0, action: x.1, keyEquivalent: x.2) }; i.submenu = s; bar.addItem(i) }
    sub("日蚀", [("退出日蚀", #selector(NSApplication.terminate(_:)), "q")])
    sub("编辑", [("撤销", Selector(("undo:")), "z"), ("剪切", #selector(NSText.cut(_:)), "x"), ("拷贝", #selector(NSText.copy(_:)), "c"), ("粘贴", #selector(NSText.paste(_:)), "v"), ("全选", #selector(NSText.selectAll(_:)), "a")])
    sub("窗口", [("关闭", #selector(NSWindow.performClose(_:)), "w"), ("最小化", #selector(NSWindow.performMiniaturize(_:)), "m")]); NSApp.mainMenu = bar
  }
  var head: String {
    if !error.isEmpty { return error }; if state["board"] as? Bool != true { return "没找到日蚀" }; if state["ask"] is J { return "Codex 在等你批准" }
    let a = state["ai"] as? String ?? ""; return a.hasPrefix("act") || a == "think" ? "Codex 正在干活" : "Codex 待命"
  }
  func left(_ k: String) -> Int? { ((state["quota"] as? J)?[k] as? [Int])?.first }
  func menuNeedsUpdate(_ m: NSMenu) {
    m.removeAllItems(); m.addItem(withTitle: head, action: nil, keyEquivalent: ""); m.addItem(.separator())
    for (k, n) in [("hour", "5 小时额度"), ("week", "本周额度")] { m.addItem(withTitle: "\(n)　" + (left(k).map { "\($0)%" } ?? "--"), action: nil, keyEquivalent: "") }
    m.addItem(.separator()); m.addItem(withTitle: "打开设置…", action: #selector(open), keyEquivalent: ",").target = self; m.addItem(withTitle: "退出日蚀", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q")
  }
  func window() {
    let c = WKWebViewConfiguration(); c.userContentController.add(self, name: "rishi"); web = WKWebView(frame: .zero, configuration: c); web.navigationDelegate = self; web.underPageBackgroundColor = .windowBackgroundColor
    win = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 1020, height: 700), styleMask: [.titled, .closable, .miniaturizable, .resizable, .fullSizeContentView], backing: .buffered, defer: false)
    win.title = "日蚀"; win.titleVisibility = .hidden; win.titlebarAppearsTransparent = true; win.isReleasedWhenClosed = false; win.delegate = self; let box = NSView(frame: NSRect(x: 0, y: 0, width: 1020, height: 700)), bar = DragBar(frame: NSRect(x: 0, y: 664, width: 1020, height: 36)); bar.below = web
    web.frame = box.bounds; web.autoresizingMask = [.width, .height]; bar.autoresizingMask = [.width, .minYMargin]; box.addSubview(web); box.addSubview(bar); win.contentView = box; win.contentMinSize = NSSize(width: 860, height: 640); win.center(); win.setFrameAutosaveName("设置")
    web.loadFileURL(URL(fileURLWithPath: res + "/settings.html"), allowingReadAccessTo: URL(fileURLWithPath: res))
  }
  @objc func open() { NSApp.setActivationPolicy(.regular); win.makeKeyAndOrderFront(nil); NSApp.activate(ignoringOtherApps: true) }
  func windowWillClose(_ n: Notification) { rec.stop(); NSApp.setActivationPolicy(.accessory) }
  func webView(_ w: WKWebView, decidePolicyFor a: WKNavigationAction, decisionHandler d: @escaping (WKNavigationActionPolicy) -> Void) { d(a.request.url?.isFileURL == true ? .allow : .cancel) }

  // --- 和页面 ---
  func js(_ o: J) { if ready { web.callAsyncJavaScript("window.rishi(JSON.parse(m))", arguments: ["m": json(o)], in: nil, in: .page) } }
  func info() { js(["ev": "info", "trusted": trusted, "login": SMAppService.mainApp.status == .enabled, "error": error]) }
  func save() { try? json(set).data(using: .utf8)?.write(to: URL(fileURLWithPath: file), options: .atomic); chmod(file, 0o600) }
  func userContentController(_ u: WKUserContentController, didReceive m: WKScriptMessage) {
    guard let d = m.body as? J, let t = d["t"] as? String else { return }
    switch t {
    case "ready": ready = true; js(["ev": "init", "set": set]); info(); if !state.isEmpty { js(state) }
    case "save": if let s = d["s"] as? J { set = s; save(); tell("reload") }
    case "page": if let k = d["k"] as? String, k.allSatisfy({ $0.isLetter }) { tell("page " + k) }
    case "hook": tell(d["on"] as? Bool == true ? "hook on" : "hook off")
    case "login": do { d["on"] as? Bool == true ? try SMAppService.mainApp.register() : try SMAppService.mainApp.unregister() } catch { note("登录项设置失败 \(error)") }; info()
    case "trust": _ = AXIsProcessTrustedWithOptions([kAXTrustedCheckOptionPrompt.takeUnretainedValue() as String: !trusted] as CFDictionary)   // 没允许过时，先让系统把日蚀加进列表
      NSWorkspace.shared.open(URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility")!)
    case "rec": if d["on"] as? Bool == true { rec.start { self.js(["ev": "rec", "r": $0]) } } else { rec.stop() }
    case "log": note("页面：\(d["m"] ?? "")")
    default: break
    }
  }
  func note(_ s: String) { log?.write((s + "\n").data(using: .utf8)!) }

  // --- 和 rishi.py ---
  func tell(_ s: String) { try? pipe?.write(contentsOf: (s + "\n").data(using: .utf8)!) }
  func start() {
    let p = Process(), i = Pipe(), o = Pipe(); p.executableURL = URL(fileURLWithPath: "/usr/bin/python3"); p.arguments = ["-B", "-u", res + "/rishi.py", "--app"]; p.standardInput = i; p.standardOutput = o; if let l = log { p.standardError = l }
    buf = Data(); o.fileHandleForReading.readabilityHandler = { h in let d = h.availableData; if d.isEmpty { h.readabilityHandler = nil } else { DispatchQueue.main.async { self.feed(d) } } }
    p.terminationHandler = { _ in DispatchQueue.main.async { self.voice.up(false); if self.quitting { return }; self.state = [:]; if self.error.isEmpty { self.error = "后台程序停了，正在重开" }; self.show(); DispatchQueue.main.asyncAfter(deadline: .now() + 3) { if !self.quitting { self.start() } } } }
    do { try p.run(); child = p; pipe = i.fileHandleForWriting } catch { self.error = "后台程序打不开"; note("\(error)"); show() }
  }
  func feed(_ d: Data) {
    buf.append(d)
    while let i = buf.firstIndex(of: 10) {
      let l = buf[buf.startIndex..<i]; buf = Data(buf[(i + 1)...]); guard let o = try? JSONSerialization.jsonObject(with: l) as? J else { continue }
      switch o["ev"] as? String {
      case "state": state = o; error = ""; show()
      case "busy": error = "测试版电脑端还开着，请先关掉它"; show()
      case "voice": if o["down"] as? Bool == true { talk() } else { voice.up(); note("语音键松开 麦克风=\(micOn())") }
      default: js(o)
      }
    }
  }
  func talk() {
    let v = set["voice"] as? J ?? [:], s = v["src"] as? String ?? "ime", c = v[s] as? J ?? (s == "ime" ? ["key": 63, "flags": "800000"] : [:])
    guard rec.mon == nil, let k = c["key"] as? Int, (0...127).contains(k), let f = (c["flags"] as? String).flatMap({ UInt64($0, radix: 16) }) else { note("语音键：还没设快捷键"); js(["ev": "nokey"]); return }
    note("语音键按下 允许=\(trusted) 前台=\(NSWorkspace.shared.frontmostApplication?.localizedName ?? "-")"); if trusted { voice.down(Key(code: UInt16(k), flags: f, toggle: c["mode"] as? String == "toggle", send: v["send"] as? Bool == true)) } else { js(["ev": "notrust"]) }
  }
  func show() { item.button?.title = (left("hour") ?? left("week")).map { " \($0)%" } ?? ""; js(state.isEmpty ? ["ev": "state", "board": false] : state); info() }
}
let app = NSApplication.shared, me = App(); app.delegate = me; app.setActivationPolicy(.accessory); app.run()
