// 日蚀固件 v0.3（可连电脑端）。板子：微雪 ESP32-C6-LCD-1.3；灯环 DIN=1，左红键=2，右银键=3（按下接地）
// 用法见 ../固件说明.md
#include <Arduino.h>
#include <Preferences.h>
#include <driver/spi_master.h>
#include <esp_timer.h>
#include <soc/gpio_reg.h>
#define HOT IRAM_ATTR   // 流体云放进内存跑，更快
#include "app.h"
enum { P_KEYL = 2, P_KEYR = 3, P_RING = 1, P_RGB = 8, P_MOSI = 6, P_SCLK = 7, P_CS = 14, P_DC = 15, P_RST = 21, P_BL = 22 };

static Device dev; static Preferences pf;
static uint16_t *buf[2]; static int cur = 0;
static uint8_t rot = 4;            // 位0 = 对调横竖，位1 = 左右镜像，位2 = 上下镜像
static int ringOff = 0, ringDir = 1, bright = 77;   // 77/255 = 30%，灯环亮度上限
static float fps = 0; static uint32_t drawUs = 0;

// ---- 屏幕 ----
static spi_device_handle_t spi; static spi_transaction_t tr[4]; static int inflight = 0;
static void cmd(uint8_t c, std::initializer_list<uint8_t> d = {}) {
  spi_transaction_t t = {}; t.length = 8; t.tx_buffer = &c; t.flags = 0; digitalWrite(P_DC, 0); spi_device_polling_transmit(spi, &t);
  digitalWrite(P_DC, 1); for (uint8_t b : d) { spi_transaction_t u = {}; u.length = 8; u.flags = SPI_TRANS_USE_TXDATA; u.tx_data[0] = b; spi_device_polling_transmit(spi, &u); }
}
static void lcdWait() { spi_transaction_t *r; while (inflight) { spi_device_get_trans_result(spi, &r, portMAX_DELAY); inflight--; } }
static void lcdWindow() {
  bool mv = rot & 1, my = rot & 4; int xo = mv && my ? 80 : 0, yo = !mv && my ? 80 : 0;   // 驱动芯片内存是 240×320，翻转时要错开 80 行
  cmd(0x36, {(uint8_t)((my ? 0x80 : 0) | (rot & 2 ? 0x40 : 0) | (mv ? 0x20 : 0))});
  cmd(0x2A, {(uint8_t)(xo >> 8), (uint8_t)xo, (uint8_t)((xo + 239) >> 8), (uint8_t)(xo + 239)});
  cmd(0x2B, {(uint8_t)(yo >> 8), (uint8_t)yo, (uint8_t)((yo + 239) >> 8), (uint8_t)(yo + 239)});
}
static void lcdPush(uint16_t *p, int rows) { spi_transaction_t &t = tr[inflight]; t = {}; t.length = rows * 240 * 16; t.tx_buffer = p; ESP_ERROR_CHECK(spi_device_queue_trans(spi, &t, portMAX_DELAY)); inflight++; }
static void lcdFrame(uint16_t *p) { lcdWait(); cmd(0x2C); for (int i = 0; i < 4; i++) lcdPush(p + i * 60 * 240, 60); }
static void lcdInit() {
  pinMode(P_DC, OUTPUT); pinMode(P_RST, OUTPUT); ledcAttach(P_BL, 20000, 10); ledcWrite(P_BL, 0);
  spi_bus_config_t b = {}; b.mosi_io_num = P_MOSI; b.miso_io_num = -1; b.sclk_io_num = P_SCLK; b.quadwp_io_num = b.quadhd_io_num = -1; b.max_transfer_sz = 60 * 480;
  spi_device_interface_config_t d = {}; d.clock_speed_hz = 80000000; d.mode = 0; d.spics_io_num = P_CS; d.queue_size = 4;
  ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &b, SPI_DMA_CH_AUTO)); ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &d, &spi));
  digitalWrite(P_RST, 0); delay(50); digitalWrite(P_RST, 1); delay(50); cmd(0x11); delay(120);   // 以下参数来自微雪官方例程
  cmd(0x3A, {0x05}); cmd(0xB0, {0x00, 0xE8}); cmd(0xB2, {0x0C, 0x0C, 0x00, 0x33, 0x33}); cmd(0xB7, {0x35}); cmd(0xBB, {0x35}); cmd(0xC0, {0x2C}); cmd(0xC2, {0x01}); cmd(0xC3, {0x13}); cmd(0xC4, {0x20}); cmd(0xC6, {0x0F}); cmd(0xD0, {0xA4, 0xA1}); cmd(0xD6, {0xA1});
  cmd(0xE0, {0xF0, 0x00, 0x04, 0x04, 0x04, 0x05, 0x29, 0x33, 0x3E, 0x38, 0x12, 0x12, 0x28, 0x30}); cmd(0xE1, {0xF0, 0x07, 0x0A, 0x0D, 0x0B, 0x07, 0x28, 0x33, 0x3E, 0x36, 0x14, 0x14, 0x29, 0x32}); cmd(0x21); cmd(0x29);
  lcdWindow();
}

// ---- 灯环 ----
static rmt_data_t sym[16 * 24];
static void ringShow(const Lamp &L) {
  static uint8_t px[16][3], old[16][3]; memset(px, 0, sizeof px); extern double testUntil_(); bool test = esp_timer_get_time() / 1e6 < testUntil_();
  for (int i = 0; i < 12; i++) { int p = ((ringOff + ringDir * i) % 16 + 16) % 16; const C3 &c = L.v[i]; px[p][0] = lroundf(cl(c.g) * bright); px[p][1] = lroundf(cl(c.r) * bright); px[p][2] = lroundf(cl(c.b) * bright); }
  if (test) memset(px, 40, sizeof px);
  static uint32_t last = 0; if (!memcmp(px, old, sizeof px) && millis() - last < 500) return; memcpy(old, px, sizeof px); last = millis();
  int k = 0; for (auto &q : px) for (uint8_t v : q) for (int b = 7; b >= 0; b--, k++) { bool h = v >> b & 1; sym[k].level0 = 1; sym[k].duration0 = h ? 8 : 4; sym[k].level1 = 0; sym[k].duration1 = h ? 4 : 8; }
  rmtWrite(P_RING, sym, k, 20);
}

// ---- 灯环自检：diag 看信号和接线，test 让 16 颗全亮 10 秒 ----
static double testUntil = 0; double testUntil_() { return testUntil; }
static void ringDiag() {
  int e = 0; for (int i = 0; i < 384; i++) { sym[i].duration0 = 4; sym[i].level0 = 1; sym[i].duration1 = 8; sym[i].level1 = 0; }
  gpio_input_enable((gpio_num_t)P_RING); bool ok = rmtWriteAsync(P_RING, sym, 384);
  volatile uint32_t *in = (volatile uint32_t *)GPIO_IN_REG; uint32_t last = 0, c0 = ESP.getCycleCount(), c1 = c0, c;
  while ((c = ESP.getCycleCount()) - c0 < 700 * 160) { uint32_t v = *in >> P_RING & 1; if (v != last) { e++; last = v; c1 = c; } }
  delay(5); rmtDeinit(P_RING); int up[3], dn[3]; const int pin[3] = {P_RING, P_KEYL, P_KEYR};
  for (int i = 0; i < 3; i++) { pinMode(pin[i], INPUT_PULLUP); delay(3); up[i] = digitalRead(pin[i]); pinMode(pin[i], INPUT_PULLDOWN); delay(3); dn[i] = digitalRead(pin[i]); }
  pinMode(P_KEYL, INPUT_PULLUP); pinMode(P_KEYR, INPUT_PULLUP); bool re = rmtInit(P_RING, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000);
  Serial.printf("DIAG send=%d edges=%d span=%luus reinit=%d | up/down ring=%d/%d keyL=%d/%d keyR=%d/%d\n", ok, e, (unsigned long)(c1 - c0) / 160, re, up[0], dn[0], up[1], dn[1], up[2], dn[2]);
}

// ---- 按键：每 4 毫秒采样，连续 5 次一致才算数，存进队列 ----
struct Ev { uint8_t k, down; int64_t t; }; static volatile Ev evq[32]; static volatile uint8_t eh = 0, et = 0; static volatile uint8_t keyNow = 0;
static void keyScan(void *) {
  static uint8_t cnt[2], st[2]; const int pin[2] = {P_KEYL, P_KEYR};
  for (int k = 0; k < 2; k++) { uint8_t v = !digitalRead(pin[k]); if (v == st[k]) cnt[k] = 0; else if (++cnt[k] >= 5) { st[k] = v; cnt[k] = 0; volatile Ev &e = evq[eh & 31]; e.k = k; e.down = v; e.t = esp_timer_get_time(); eh = eh + 1; } }
  keyNow = st[0] | st[1] << 1;
}

// ---- 校准：屏幕方向（第 1 步），灯环方向（第 2 步） ----
static int calStep = 0;
static void save() { pf.putUChar("rot", rot); pf.putInt("roff", ringOff); pf.putInt("rdir", ringDir); pf.putInt("bri", bright); }
static void calKey(int k) {
  if (calStep == 1) { if (!k) { rot = (rot + 1) & 7; lcdWait(); lcdWindow(); } else calStep = 2; }
  else { if (!k) { ringOff = (ringOff + 1) & 15; if (!ringOff) ringDir = -ringDir; } else { calStep = 0; dev.calib = false; save(); } }
}

// ---- 电脑端的设置：存在板子里，拔掉电脑也有效。改完 3 秒才写入，拖滑块时不会反复擦写 ----
static double dirty = 0;
static Cfg cfgNow() { Cfg c; memset(&c, 0, sizeof c); memcpy(c.order, dev.order, 5); c.cnt = dev.cnt; c.focus = dev.focusMin; c.rest = dev.restMin; c.pet = dev.pet; c.park = dev.parkAsk; c.low = lroundf(lowQ * 100); c.bri = bright; c.warm = Lwarm; c.tint[0] = TINT[0][0]; c.tint[1] = TINT[0][1]; return c; }
static void cfgSave() { Cfg c = cfgNow(), o; if (pf.getBytesLength("cfg") == sizeof o && pf.getBytes("cfg", &o, sizeof o) == sizeof o && !memcmp(&c, &o, sizeof c)) return; pf.putBytes("cfg", &c, sizeof c); }
static void cfgLoad() {
  Cfg c; if (pf.getBytesLength("cfg") != sizeof c || pf.getBytes("cfg", &c, sizeof c) != sizeof c) return;
  char s[6] = ""; for (int i = 0; i < c.cnt && i < 5; i++) s[i] = '0' + c.order[i], s[i + 1] = 0;
  dev.setPages(s); dev.focusMin = constrain(c.focus, 5, 90); dev.restMin = constrain(c.rest, 1, 30); dev.pet = c.pet & 1; dev.parkAsk = c.park; lowQ = c.low / 100.f; bright = constrain(c.bri, 0, 77); Lwarm = c.warm; TINT[0][0] = c.tint[0]; TINT[0][1] = c.tint[1];
}
static bool cfgCmd(const char *a) { for (const char *q : {"pages", "focus", "pet", "park", "low", "bri", "warm", "tint"}) if (!strcmp(a, q)) return true; return false; }
static bool cfgSet(const char *a, const char *b, int v, const char *s, double now) {
  auto is = [&](const char *q) { return !strcmp(a, q); }; int x, y, z; bool ok = *b;
  if (!ok) return false;
  if (is("pages")) ok = dev.setPages(b); else if (is("pet")) dev.pet = v ? 1 : 0; else if (is("park")) dev.parkAsk = v; else if (is("low")) lowQ = constrain(v, 0, 90) / 100.f;
  else if (is("bri")) bright = constrain(v, 0, 30) * 255 / 100;
  else if (is("focus")) { ok = sscanf(s, "%*s %d %d", &x, &y) == 2; if (ok) { dev.focusMin = constrain(x, 5, 90); dev.restMin = constrain(y, 1, 30); } }
  else if (is("warm")) { ok = sscanf(s, "%*s %d %d %d", &x, &y, &z) == 3; if (ok) Lwarm = {cl(x / 1000.f), cl(y / 1000.f), cl(z / 1000.f)}; }
  else if (is("tint")) { unsigned p, q; ok = sscanf(s, "%*s %x %x", &p, &q) == 2; auto h = [](unsigned u) { return RGB{(int)(u >> 16 & 255), (int)(u >> 8 & 255), (int)(u & 255)}; }; if (ok) { TINT[0][0] = h(p); TINT[0][1] = h(q); } }
  if (ok) dirty = now; return ok;
}

// ---- USB 串口命令 ----
static void command(char *s, double now) {
  char a[16] = "", b[16] = ""; int n = sscanf(s, "%15s %15s %*s", a, b); if (n < 1) return; int v = atoi(b), w = 0; sscanf(s, "%*s %*s %d", &w); auto is = [&](const char *q) { return !strcmp(a, q); };
  if (dev.shot >= 0 && !is("info") && !is("rot") && !is("ring") && !is("bri") && !is("grab") && !is("diag") && !is("test") && !is("freeze") && !is("shot") && !is("live") && !is("quota") && !is("wait") && !is("bye") && !cfgCmd(a)) { dev.shot = -1; dev.frozen = -1; dev.idle(); }
  if (is("idle")) dev.idle(); else if (is("think")) dev.setAi(AI_THINK, now); else if (is("act")) dev.setAi(AI_ACT, now, n > 1 ? v : 1);
  else if (is("ask")) dev.request(false, v % 3, now, w ? w : 1); else if (is("danger")) dev.request(true, 3 + v % 3, now, w ? w : 1);
  else if (is("done")) dev.finish(now, n > 1 ? v : 3); else if (is("err")) dev.fail(now); else if (is("off")) dev.off = v != 0 || n < 2; else if (is("stop")) { dev.ai = 0; dev.play(FX_STOP, now); }
  else if (is("night")) { if (!dev.run) dev.night = true; if (strlen(b) == 5) strcpy(dev.clock, b); } else if (is("quota")) { dev.q = cl(v / 100.f); dev.w = cl(w / 100.f); int m, d; if (sscanf(s, "%*s %*s %*s %d %d", &m, &d) == 2) { dev.rstMin = constrain(m, 0, 5999); dev.rstDay = constrain(d, 0, 6); } if (dev.live >= 0) return; }
  else if (is("live")) { bool first = dev.live < 0; if (first) dev.off = false; dev.live = now; Serial.printf("LIVE %d %d\n", first, dev.shot); return; }   // 心跳：10 秒没有就显示未连接
  else if (is("req")) { int id, d, vb, k, at = 0; if (sscanf(s, "%*s %d %d %d %d %n", &id, &d, &vb, &k, &at) < 4 || !at) { Serial.println("ERR req"); return; } dev.drop(); dev.request(d, constrain(vb, 0, 8), now, k); dev.reqId = id; dev.real = true; strlcpy(dev.obj, s + at, sizeof dev.obj); }
  else if (is("wait")) dev.wait = v; else if (is("drop")) dev.drop(); else if (is("rest")) dev.rest(); else if (is("bye")) { dev.live = -1; dev.drop(); dev.rest(); }
  else if (is("page")) { dev.page = abs(v) % 5; dev.enter(now); } else if (is("boot")) { dev.bootAt = now; dev.play(FX_RESET, now); }
  else if (is("shot")) { if (n > 1) dev.setShot(v, now); else { dev.shot = -1; dev.frozen = -1; dev.idle(); } } else if (is("freeze")) dev.frozen = dev.frozen < 0 ? now : -1;
  else if (is("rot")) { rot = v & 7; lcdWait(); lcdWindow(); save(); } else if (is("ring")) { ringOff = v & 15; ringDir = w < 0 ? -1 : 1; save(); } else if (cfgCmd(a)) { if (!cfgSet(a, b, v, s, now)) { Serial.println("ERR cfg"); return; } }
  else if (is("diag")) { ringDiag(); return; } else if (is("test")) testUntil = now + (n > 1 ? v : 10); else if (is("grab")) { uint16_t *p = buf[cur ^ 1]; Serial.setTxTimeoutMs(500); Serial.println("GRAB"); for (int i = 0; i < 480; i++) Serial.write((uint8_t *)(p + i * 120), 240); Serial.setTxTimeoutMs(0); return; }
  else if (!is("info")) { Serial.println("ERR ?"); return; }
  char pg[6] = ""; for (int i = 0; i < dev.cnt; i++) pg[i] = '0' + dev.order[i], pg[i + 1] = 0;
  Serial.printf("OK fps=%.1f draw=%lums heap=%lu keys=%d page=%d shot=%d rot=%d ring=%d,%d bri=%d fw=0.3 pages=%s\n", fps, (unsigned long)drawUs / 1000, (unsigned long)ESP.getFreeHeap(), keyNow, dev.page, dev.shot, rot, ringOff, ringDir, bright * 100 / 255, pg);
}

static uint16_t *need(size_t n, uint32_t caps) { void *p = heap_caps_calloc(1, n, caps); if (!p) { while (true) { Serial.printf("内存不足 %u\n", (unsigned)n); delay(1000); } } return (uint16_t *)p; }
void setup() {
  Serial.setRxBufferSize(512); Serial.begin(115200); Serial.setTxTimeoutMs(0);
  pinMode(P_KEYL, INPUT_PULLUP); pinMode(P_KEYR, INPUT_PULLUP); rgbLedWrite(P_RGB, 0, 0, 0);
  pf.begin("rishi"); rot = pf.getUChar("rot", rot) & 7; ringOff = pf.getInt("roff", ringOff); ringDir = pf.getInt("rdir", ringDir); bright = constrain(pf.getInt("bri", bright), 0, 77); cfgLoad();
  for (auto &b : buf) b = need(115200, MALLOC_CAP_DMA); cov = (uint8_t *)need(57600, MALLOC_CAP_8BIT); grid = (uint8_t(*)[3])need(GN * GN * 3, MALLOC_CAP_8BIT); gfxInit();
  rmtInit(P_RING, RMT_TX_MODE, RMT_MEM_NUM_BLOCKS_1, 10000000); ringShow(dim(lSleep(0), 0));
  lcdInit(); lcdFrame(buf[1]); lcdWait(); ledcWrite(P_BL, 1023);
  dev.calKey = calKey; emit = [](const char *s) { Serial.println(s); };
  delay(30); if (!digitalRead(P_KEYL) && !digitalRead(P_KEYR)) { dev.calib = true; calStep = 1; }   // 按着两颗键上电 = 校准方向
  esp_timer_handle_t h; esp_timer_create_args_t a = {}; a.callback = keyScan; a.name = "keys"; esp_timer_create(&a, &h); esp_timer_start_periodic(h, 4000);
  double now = esp_timer_get_time() / 1e6; if (!dev.calib) { dev.bootAt = now; dev.play(FX_RESET, now); }
}

void loop() {
  static double prev = 0, t0 = 0; static int key = -1, askId = -1; static char ln[112]; static int len = 0;
  int64_t us = esp_timer_get_time(); double now = us / 1e6, dt = now - prev; prev = now; if (dt > 0) fps += (1 / dt - fps) * .05f;
  while (et != eh) { volatile Ev &e = evq[et & 31]; double t = e.t / 1e6; if (e.down) dev.down(e.k, t); else dev.up(e.k, t); et = et + 1; }
  while (Serial.available()) { char c = Serial.read(); if (c == '\n' || c == '\r') { ln[len] = 0; if (len) command(ln, now); len = 0; } else if (len < 111) ln[len++] = c; }
  if (dirty && now - dirty > 3) { dirty = 0; cfgSave(); }
  dev.tick(now, dt); double T = dev.frozen >= 0 ? dev.frozen : now;
  ringShow(dev.lamp(T));

  double from; int s = dev.pick(T, &from); bool fresh = s != key || (s == SC_ASK && askId != dev.askId);
  fb = buf[cur]; memset(fb, 0, 115200);
  static double sw = -1; if (fresh) { key = s; askId = dev.askId; sw = now; }
  int64_t u = esp_timer_get_time(); dev.draw(s, T - from, T); drawUs = esp_timer_get_time() - u;
  float a = sm(0, .24f, now - sw);
  if (a < 1) {   // 切换：新画面从 93% 放大并淡入，旧画面留在另一块缓存里
    lcdWait(); uint16_t *old = buf[cur ^ 1]; int z = 65536 / (.93f + .07f * a), A = a * 32; static uint16_t *lb = nullptr; if (!lb) lb = need(2 * 30 * 480, MALLOC_CAP_DMA); cmd(0x2C); int w = 0;
    for (int y0 = 0; y0 < 240; y0 += 30, w ^= 1) { uint16_t *o = lb + w * 30 * 240;
      if (inflight > 1) { spi_transaction_t *r; spi_device_get_trans_result(spi, &r, portMAX_DELAY); inflight--; }
      for (int y = y0; y < y0 + 30; y++) { int sy = 120 + ((y - 120) * z >> 16); const uint16_t *q = sy >= 0 && sy < 240 ? fb + sy * 240 : nullptr;
        for (int x = 0; x < 240; x++) { int sx = 120 + ((x - 120) * z >> 16); uint32_t n = q && sx >= 0 && sx < 240 ? q[sx] : 0, m = old[y * 240 + x]; if (!(n | m)) { *o++ = 0; continue; }
          n = (n | n << 16) & 0x07E0F81F; m = (m | m << 16) & 0x07E0F81F; m = (m * (32 - A) + n * A) >> 5 & 0x07E0F81F; *o++ = m | m >> 16; } }
      static spi_transaction_t q2[2]; spi_transaction_t &t = q2[w]; t = {}; t.length = 30 * 240 * 16; t.tx_buffer = lb + w * 30 * 240; ESP_ERROR_CHECK(spi_device_queue_trans(spi, &t, portMAX_DELAY)); inflight++; }
    lcdWait();
  } else { lcdFrame(fb); cur ^= 1; }
  int64_t left = 25000 - (esp_timer_get_time() - us); if (left > 1000) delay(left / 1000); else yield();
}
