// 日蚀的画面、灯语、按键逻辑。对应 界面/源文件/ui.js 和 灯语/源文件/lamp.js，数值以那两份为准。
#pragma once
#include "gfx.h"
#include "man.h"
#include <stdio.h>

// ================= 灯语：12 颗可见灯，0 = 左下（红键），11 = 右下（银键） =================
struct C3 { float r, g, b; };
static inline C3 mul(C3 c, float k) { return {c.r * k, c.g * k, c.b * k}; }
static inline C3 mix(C3 a, C3 b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
static inline C3 mxx(C3 a, C3 b) { return {fmaxf(a.r, b.r), fmaxf(a.g, b.g), fmaxf(a.b, b.b)}; }
static C3 Lwarm{1,.46f,.16f};   // 额度灯颜色，电脑端可改
static float lowQ = .2f;               // 额度低于多少时提醒
static const C3 Lice{.03f,.33f,1}, Lamber{1,.24f,0}, Lgreen{.02f,1,.1f}, Lred{1,.012f,.008f}, Lviolet{.42f,.06f,1}, Lwhite{1,.93f,.8f}, Lmoon{.62f,.78f,1}, Lgold{1,.6f,.14f}, Lpink{1,.07f,.38f}, L0{0,0,0};
struct Lamp { C3 v[12]; };
#define EACH for (int i = 0; i < 12; i++)
static float beat(float t, float T) { t = fmodf(t, T) / T; return fmaxf(gs((t - .12f) / .07f), .8f * gs((t - .36f) / .08f)); }
static float dot_(float i, float x, float w = .8f) { return gs((i - x) / w); }
static C3 hue(float h) { float o[3] = {0, 4, 2}, q[3]; for (int j = 0; j < 3; j++) { float x = fmodf(fmodf(h * 6 + o[j], 6) + 6, 6), c = cl(fabsf(x - 3) - 1); q[j] = c * c; } return {q[0], q[1], q[2]}; }
static C3 sun(float x) { return x < .5f ? mix({1,.55f,.08f}, {1,.16f,.1f}, x * 2) : mix({1,.16f,.1f}, {.85f,.04f,.5f}, x * 2 - 1); }
static Lamp blend(const Lamp &a, const Lamp &b, float k) { Lamp o; EACH o.v[i] = mix(a.v[i], b.v[i], k); return o; }
static Lamp dim(const Lamp &a, float k) { Lamp o; EACH o.v[i] = mul(a.v[i], k); return o; }
static Lamp lArc(float q, float t, C3 c) { Lamp o; EACH { float k = cl(q * 12 - i); if (q < lowQ && i == (int)ceilf(q * 12) - 1) k *= .15f + .85f * br(t, 1.8f); o.v[i] = mul(c, k * (.86f + .06f * sinf(TAU * t / 6)) + .012f); } return o; }
static Lamp lThink(float t) { Lamp o; EACH o.v[i] = mul(Lice, .1f + .62f * br(t - fabsf(i - 5.5f) * .09f, 4)); return o; }
static Lamp lAct(float t, int n) { Lamp o; EACH { float k = 0; for (int j = 0; j < n; j++) { float h = fmodf((t / 2.4f + (float)j / n) * 16, 16), d = fmodf(h - i + 16, 16); k = fmaxf(k, fmaxf(expf(-d / (2.7f / sqrtf(n))), d > 15 ? d - 15 : 0)); } o.v[i] = mul(Lice, .035f + k * 1.05f); } return o; }
static Lamp lAsk(float t) { Lamp o; float p = br(t, 1.6f); EACH o.v[i] = i < 3 ? mul(Lred, .6f) : i > 8 ? mul(Lgreen, .85f) : i > 3 && i < 8 ? mul(Lamber, .2f + .8f * p) : L0; return o; }
static Lamp lDanger(float t, float h) { Lamp o; float b = beat(t, 1.5f); EACH { C3 a = i < 2 ? mul(Lred, .6f) : i == 11 ? mul(Lgreen, .25f + .6f * br(t, 1.5f)) : i > 2 && i < 10 ? mul(Lamber, .12f + .88f * b) : L0; o.v[i] = mix(a, Lgreen, cl(h * 12 - (11 - i))); } return o; }
static Lamp lError(float t) { Lamp o; EACH o.v[i] = i == 5 || i == 6 ? L0 : mul(Lred, .12f + .55f * br(t, 3)); return o; }
static Lamp lTalk(float t) { Lamp o; EACH { float s = fmaxf(0, sinf(TAU * (t * 1.05f - fabsf(i - 5.5f) / 8))); o.v[i] = mul(Lviolet, .14f + .86f * s * s); } return o; }
static Lamp lOffline(float t) { Lamp o; EACH o.v[i] = mul(Lmoon, i == 0 ? .35f * br(t, 2.4f) : i == 11 ? .35f * br(t + 1.2f, 2.4f) : .004f); return o; }
static Lamp lFocus(float t, float f, bool pause) { Lamp o; float r = (1 - f) * 12, e = pause ? .35f + .35f * br(t, 3) : .9f; EACH { float k = cl(r - i); if (i == (int)ceilf(r) - 1) k *= .55f + .45f * br(t, 2); o.v[i] = mul(sun(i / 11.f), k * e + .01f); } return o; }
static Lamp lRest(float t, float f, bool pause) { Lamp o; float r = (1 - f) * 12; EACH o.v[i] = mul(sun(i / 11.f), cl(r - i) * (pause ? .15f : .25f + .25f * br(t, 5)) + .01f); return o; }
static Lamp lFish(float t) { Lamp o; EACH { float w = .5f + .5f * sinf(i * .9f - t * 1.1f), v = .5f + .5f * sinf(i * .45f + t * .7f); o.v[i] = mul(mix({0,.2f,.5f}, {0,.75f,.42f}, v), .12f + .6f * w * w); } return o; }
static Lamp lChase(float pos, int dir, int gap) { Lamp o; EACH { float d = (pos - i) * dir, k = fmaxf(d >= 0 ? expf(-d / 1.1f) : cl(1 + d), 0); o.v[i] = mxx(mul(Lwhite, k), i == gap ? mul(Lpink, .75f) : L0); } return o; }
static Lamp lSleep(float t) { Lamp o; EACH o.v[i] = mul(Lmoon, i == 5 ? .05f + .03f * br(t, 8) : 0); return o; }
static Lamp stopFill(const Lamp &b, float h) { Lamp o; EACH o.v[i] = mix(b.v[i], Lred, cl(h * 12 - i)); return o; }
static Lamp lParked(const Lamp &b, float t) { Lamp o; float k = .15f + .85f * beat(t, 2.2f); EACH o.v[i] = i == 5 || i == 6 ? mul(Lamber, k) : mul(b.v[i], i == 4 || i == 7 ? 0 : .22f); return o; }

enum Fx { FX_NONE, FX_TAPR, FX_TAPL, FX_ARRIVE, FX_OK, FX_NO, FX_STOP, FX_START, FX_DONE, FX_BIG, FX_RESET, FX_FAIL, FX_DRAIN, FX_LOCKED, FX_POKE, FX_FEED, FX_HIT, FX_MISS };
static const float FXD[] = {0, .3f, .3f, .8f, 1, .9f, 1.2f, 1, 2, 5, 1.6f, 1, .35f, .25f, .6f, 1, .4f, .45f};
static Lamp lFx(int n, float t, const Lamp &b, float h, bool left, C3 g, float q) {
  Lamp o = b;
  switch (n) {
    case FX_TAPR: case FX_TAPL: EACH o.v[i] = mxx(mul(b.v[i], .55f), mul(Lwhite, dot_(i, n == FX_TAPR ? 11 - t * 17 : t * 17) * (1 - t / .3f))); break;
    case FX_ARRIVE: { float k = sm(0, .7f, t) * 6.2f; EACH o.v[i] = mix(mul(b.v[i], .25f * (1 - t / .8f)), Lamber, cl(k - (i < 11 - i ? i : 11 - i))); break; }
    case FX_OK: { float a = sm(0, .35f, t) * 13, z = sm(.5f, .95f, t) * 13; EACH { float d = 11 - i, k = cl(a - d) * (1 - cl(z - d)); o.v[i] = mxx(mul(b.v[i], sm(.6f, 1, t) * cl(z - d)), mul(Lgreen, k)); } break; }
    case FX_NO: { float x = t < .3f ? sm(0, .3f, t) * 7 : 7 * (1 - sm(.36f, .75f, t)); EACH o.v[i] = mul(Lred, cl(x - i)); o = blend(o, b, sm(.7f, .9f, t)); break; }
    case FX_STOP: if (t < .12f) EACH o.v[i] = Lred; else o = dim(b, sm(.7f, 1.2f, t)); break;
    case FX_START: { Lamp w = lArc(q, 0, Lwarm); float k = sm(0, .6f, t) * 13.5f; EACH o.v[i] = mxx(mul(w.v[i], 1 - cl(k - i)), mul(b.v[i], sm(.55f, 1, t))); break; }
    case FX_DONE: { if (t < .25f) return dim(b, 1 - sm(0, .2f, t)); float r = t < .5f ? 0 : sm(.5f, 1.05f, t) * 10, f = sm(.25f, .38f, t); EACH { float d = abs(i - 8); o.v[i] = mxx(mul(Lwhite, f * dot_(i, 8, .75f) * 1.6f * (1 - sm(.9f, 1.4f, t))), mul(mix(Lwhite, g, sm(0, 4, d)), cl(r - d))); } o = blend(o, b, sm(1.35f, 2, t)); break; }
    case FX_BIG: { if (t < 1.2f) return lFx(FX_DONE, t, b, h, left, g, q); Lamp a; EACH a.v[i] = mul(hue(i / 12.f - t * .42f), .95f); o = blend(blend(lFx(FX_DONE, 1.2f, b, h, left, g, q), a, sm(1.05f, 1.6f, t)), b, sm(4.1f, 5, t)); break; }
    case FX_RESET: { float x = sm(0, 1.1f, t) * 12.5f; EACH o.v[i] = mxx(mul(Lwarm, cl(x - i)), mul(Lwhite, dot_(i, x) * (1 - sm(1, 1.2f, t)))); o = blend(o, b, sm(1.2f, 1.6f, t)); break; }
    case FX_FAIL: { float k = fmaxf(gs((t - .12f) / .09f), gs((t - .52f) / .09f)); EACH o.v[i] = mul(Lred, k); o = blend(o, b, sm(.75f, 1, t)); break; }
    case FX_DRAIN: { float x = h * (1 - t / .35f) * 12; EACH o.v[i] = mix(b.v[i], left ? Lred : Lgreen, cl(x - (left ? i : 11 - i))); break; }
    case FX_LOCKED: o = dim(b, .45f + .55f * t / .25f); break;
    case FX_POKE: EACH o.v[i] = mxx(mul(b.v[i], .6f), mul(Lpink, dot_(fabsf(i - 5.5f), t * 11, 1.1f) * (1 - t / .6f))); break;
    case FX_FEED: EACH o.v[i] = mxx(b.v[i], mul({.5f, 1, .7f}, dot_(i, t * 13, 1.2f) * (1 - t))); break;
    case FX_HIT: EACH o.v[i] = mul(Lpink, 1 - t / .4f); break;
    case FX_MISS: o = dim(b, .15f + .85f * sm(.2f, .45f, t)); break;
  }
  return o;
}

// ================= 设备逻辑 =================
enum { PET, QUOTA, FOCUS, FISH, CHASE };
enum { AI_NONE, AI_THINK, AI_ACT };
enum { SC_HOME, SC_THINK, SC_ACT, SC_QUOTA, SC_FOCUS, SC_FISH, SC_CHASE, SC_ASK, SC_OK, SC_NO, SC_STOP, SC_TALK, SC_DONE, SC_ERR, SC_OFF, SC_NIGHT, SC_BOOT, SC_CALIB };
#define SHOTS 16   // 摆拍模式的画面数
static void (*emit)(const char *) = nullptr;   // 把按键结果报给电脑
static void say(const char *s) { if (emit) emit(s); }

struct Device {
  int page = 0, ai = 0, n = 1, wait = 1, verb = 0; bool week = false, ask = false, danger = false, parked = false, err = false, off = false, night = false, talk = false, run = false, pause = false, pend = false, pendDanger = false;
  double askAt = 0; float q = .7f, w = .45f; double f = 0; int score = 0, gap = 7; float speed = 6; double chT = 0;
  struct { bool on = false, used = false; double t = 0; } held[2];          // 0 左红 1 右银
  bool raw[2] = {false, false}; double bothT = -1;
  int fx = 0; double fxT = 0; float fxH = 0; bool fxL = false; C3 fxC = Lgold;
  int toast = 0; double toastT = 0; float toastD = 0; int mins = 3; double feedT = -9, pokeT = -9, bootAt = -1; char clock[6] = "23:48";
  bool calib = false; int shot = -1; double shotT = 0, frozen = -1; float demoHold = 0; int askId = 0;
  int reqId = 0, rstMin = 134, rstDay = 0; char obj[41] = ""; bool real = false; double live = -1;   // 电脑端：请求编号、重置时间、对象名、最近一次心跳

  uint8_t order[5] = {PET, QUOTA, FOCUS, FISH, CHASE}; int cnt = 5, focusMin = 25, restMin = 5, pet = 0; bool brk = false, parkAsk = true;   // 电脑端设置：页面顺序、番茄钟、桌宠、番茄钟期间请求只亮光点
  void nextPage() { int i = 0; while (i < cnt && order[i] != page) i++; page = order[(i + 1) % cnt]; }
  bool setPages(const char *s) {   // 例如 "0213"：桌宠、番茄钟、额度、鱼缸，不显示追光。桌宠必须在第一个
    int m = strlen(s), seen = 0; if (m < 1 || m > 5 || s[0] != '0') return false; for (int i = 0; i < m; i++) { int p = s[i] - '0'; if (p < 0 || p > 4 || seen >> p & 1) return false; seen |= 1 << p; }
    for (int i = 0; i < m; i++) order[i] = s[i] - '0'; cnt = m; if (!(seen >> FOCUS & 1)) run = pause = brk = false; if (!(seen >> page & 1)) { page = PET; week = false; } return true;
  }
  float span() { return (brk ? restMin : focusMin) * 60.f; }
  void play(int n_, double now) {
    fx = n_; fxT = now; fxC = Lgold; int s = 0; float d = 0;
    if (n_ == FX_OK) s = SC_OK, d = .95f; else if (n_ == FX_NO) s = SC_NO, d = .9f; else if (n_ == FX_STOP) s = SC_STOP, d = 1.6f; else if (n_ == FX_DONE) s = SC_DONE, d = 3; else if (n_ == FX_BIG) s = SC_DONE, d = 5;
    if (s) toast = s, toastT = now, toastD = d; else if (n_ == FX_TAPR || n_ == FX_TAPL || n_ == FX_POKE || n_ == FX_FEED || n_ == FX_START || n_ == FX_ARRIVE) toast = 0;
    if (n_ == FX_FEED) feedT = now; if (n_ == FX_POKE) pokeT = now;
  }
  void calm() { err = off = night = false; }
  void setAi(int a, double now, int k = 1) { calm(); bool was = ai; ai = a; n = k < 1 ? 1 : k > 3 ? 3 : k; if (a && !was) play(FX_START, now); }
  void finish(double now, int m) { ai = 0; ask = parked = false; mins = m; play(m >= 10 ? FX_BIG : FX_DONE, now); }
  void open(bool d, double now) { ask = true; danger = d; askAt = now; askId++; parked = false; held[0].on = held[1].on = false; play(FX_ARRIVE, now); }
  void request(bool d, int v, double now, int k = 1) { real = false; reqId = 0; calm(); if (!ai) ai = AI_ACT; verb = v; wait = k; if (page == FOCUS && run && !brk && parkAsk) { parked = true; danger = d; return; } if (talk) { pend = true; pendDanger = d; return; } open(d, now); }
  void fail(double now) { ask = parked = false; ai = 0; err = true; play(FX_FAIL, now); }
  void idle() { ai = 0; ask = parked = talk = run = pause = brk = pend = week = false; page = 0; calm(); toast = fx = 0; bootAt = -1; demoHold = 0; score = 0; f = 0; feedT = pokeT = -9; }
  bool canStop() { return page == PET || page == QUOTA ? ai != 0 : page == FOCUS ? run : false; }
  void key(const char *s) { char b[32]; if (reqId) { snprintf(b, 32, "%s %d", s, reqId); say(b); } else say(s); }   // 带上请求编号，电脑端才知道批的是哪一个
  void drop() { ask = parked = pend = false; held[0].on = held[1].on = false; reqId = 0; if (fx == FX_ARRIVE) fx = 0; }   // 电脑上已经处理了，撤下请求
  void rest() { ai = 0; calm(); }                             // 空闲，但不动番茄钟和当前页
  void answer(bool ok, double now) { ask = false; play(ok ? FX_OK : FX_NO, now); ai = ok ? AI_ACT : AI_THINK; n = 1; key(ok ? "KEY ok" : "KEY no"); reqId = 0; }
  float ball(double now, int *dir = nullptr) { float s = fmod((now - chT) * speed, 22); if (dir) *dir = s < 11 ? 1 : -1; return s < 11 ? s : 22 - s; }
  void enter(double now) { week = false; if (page == CHASE) { chT = now; gap = 7; speed = 6; score = 0; } }
  void action(double now) {
    if (page == PET) play(FX_POKE, now); else if (page == QUOTA) { week = !week; play(FX_TAPL, now); }
    else if (page == FOCUS) { if (!run) { run = true; pause = brk = false; f = 0; } else pause = !pause; play(FX_TAPL, now); }
    else if (page == FISH) play(FX_FEED, now);
    else { bool ok = fabsf(ball(now) - gap) < .9f; chT = now; if (ok) { gap = (gap + 5) % 10 + 1; speed += .8f; score++; } else { speed = 6; score = 0; } play(ok ? FX_HIT : FX_MISS, now); }
  }
  void both(double now) {
    held[0].on = held[1].on = false; talk = false;
    if (ask) { parked = true; ask = false; page = 0; play(FX_TAPL, now); key("KEY later"); }
    else if (parked && page == 0) open(danger, now); else { page = 0; play(FX_TAPR, now); }
  }
  // ---- 摆拍模式：银键换画面，红键定格 ----
  void setShot(int k, double now) {
    idle(); shot = (k + SHOTS) % SHOTS; shotT = now; frozen = -1; restage(now); char b[24]; snprintf(b, 24, "SHOT %d", shot); say(b);
  }
  void restage(double now) {
    shotT = now;
    switch (shot) {
      case 0: break;                                              // 桌宠
      case 1: setAi(AI_THINK, now); break;
      case 2: setAi(AI_ACT, now, 1); break;
      case 3: setAi(AI_ACT, now, 3); break;
      case 4: ai = AI_ACT; request(false, 0, now); break;         // 改文件
      case 5: ai = AI_ACT; request(true, 3, now); break;          // 删文件
      case 6: finish(now, 3); break;
      case 7: finish(now, 26); break;
      case 8: page = QUOTA; break;
      case 9: page = FOCUS; run = true; f = 24. / span(); break;
      case 10: page = FISH; break;
      case 11: page = CHASE; enter(now); break;
      case 12: talk = true; break;
      case 13: play(FX_STOP, now); break;
      case 14: night = true; break;
      case 15: bootAt = now; play(FX_RESET, now); break;
    }
  }
  void down(int k, double now) {
    raw[k] = true;
    if (raw[0] && raw[1]) { bothT = now; if (shot < 0 && !calib) both(now); return; }
    if (calib || shot >= 0) return; say("KEY hit"); if (!held[k].on) held[k] = {true, false, now};
    if (night) { night = false; held[k].used = true; }           // 夜里第一下只是叫醒它
  }
  void up(int k, double now) {
    bool two = bothT >= 0; raw[k] = false; if (!raw[0] && !raw[1]) bothT = -1; if (two) { held[k].on = false; return; }
    if (calib) { if (calKey) calKey(k); return; }
    if (shot >= 0) { if (k) setShot(shot + 1, now); else frozen = frozen < 0 ? now : -1; if (!k && frozen < 0) restage(now); return; }
    auto h = held[k]; held[k].on = false;
    if (!h.on || h.used) { if (talk && k == 1) { talk = false; say("KEY talk0"); if (pend) { pend = false; open(pendDanger, now); } else setAi(AI_THINK, now); } return; }
    float d = now - h.t;
    if (ask) {
      if (h.t - askAt < .8) { play(FX_LOCKED, now); return; }
      if (k == 0) { answer(false, now); return; } if (!danger) { answer(true, now); return; }
      play(FX_DRAIN, now); fxH = cl(d); fxL = false; return;
    }
    if (err) { err = false; play(k ? FX_TAPR : FX_TAPL, now); return; }
    if (k == 0 && d > .35f && canStop()) { play(FX_DRAIN, now); fxH = cl(d); fxL = true; return; }
    if (k == 1) { if (parked && page == FOCUS) { open(danger, now); return; } nextPage(); play(FX_TAPR, now); enter(now); return; }
    action(now);
  }
  void (*calKey)(int) = nullptr;
  void tick(double now, double dt) {
    if (live >= 0 && now - live > 10) { live = -1; drop(); ai = 0; err = night = false; off = true; }   // 电脑端没声音了
    if (bothT >= 0 && raw[0] && raw[1] && now - bothT > 1.5) { bothT = now + 1e9; if (shot >= 0) { shot = -1; idle(); frozen = -1; say("SHOT off"); play(FX_TAPR, now); } else if (!calib) setShot(0, now); }
    if (shot >= 0) {
      if (frozen >= 0) return; float L = shot == 6 ? 4 : shot == 7 ? 6 : shot == 13 ? 2.6f : shot == 15 ? 4.2f : 0, u = now - shotT;
      if (L > 0 && u > L) restage(now); if (shot == 5) { float h = fmodf(u, 5); demoHold = h > 3 ? cl(h - 3) : 0; }
    }
    if (run && !pause) { f += dt / span(); if (f >= 1) { f = 0; if (brk) { run = brk = false; play(FX_RESET, now); say("FOCUS rest"); } else { brk = true; mins = focusMin; play(FX_DONE, now); fxC = Lpink; say("FOCUS done"); } } }
    if (shot >= 0) return;
    for (int k = 1; k >= 0; k--) {
      auto &h = held[k]; if (!h.on || h.used) continue; float d = now - h.t;
      if (ask) { if (h.t - askAt < .8) continue; if (k == 1 && danger && d >= 1) { h.used = true; answer(true, now); } else if (k == 0 && d >= 1) { h.used = true; ask = false; ai = 0; play(FX_STOP, now); key("KEY nostop"); reqId = 0; } }
      else if (k == 1 && d >= .45f && !talk && !err) { h.used = true; talk = true; say("KEY talk1"); }
      else if (k == 0 && d >= 1 && canStop()) { h.used = true; if (page == FOCUS) { run = brk = false; f = 0; } else { ai = 0; say("KEY stop"); } play(FX_STOP, now); }
    }
  }
  float hold(int k, double now) { return held[k].on && !held[k].used && held[k].t - askAt >= .8 ? cl(now - held[k].t) : 0; }
  Lamp base(double now) {
    float t = now; Lamp b; if (off) return lOffline(t); if (night) return lSleep(t);
    if (ask) { b = danger ? lDanger(t, fmaxf(demoHold, hold(1, now))) : lAsk(t); float l = hold(0, now); return l > .3f ? stopFill(b, l) : b; }
    if (err) return lError(t); if (talk) return lTalk(t);
    if (page == FOCUS) b = brk ? lRest(t, f, pause) : lFocus(t, run ? f : 0, pause || !run); else if (page == FISH) b = lFish(t); else if (page == CHASE) { int d; float p = ball(now, &d); b = lChase(p, d, gap); }
    else if (week) b = lArc(w, t, Lmoon); else b = ai == AI_THINK ? lThink(t) : ai == AI_ACT ? lAct(t, n) : lArc(q, t, Lwarm);
    if (held[0].on && !held[0].used && canStop() && now - held[0].t > .2) b = stopFill(b, now - held[0].t);
    return parked ? lParked(b, t) : b;
  }
  Lamp lamp(double now) {
    if (calib) { Lamp o; EACH o.v[i] = i == 0 ? Lwhite : i < 6 ? mul(Lred, .6f) : mul(Lgreen, .6f); return o; }
    Lamp b = base(now); if (!fx) return b; float t = now - fxT; if (t >= FXD[fx]) { if (frozen < 0) fx = 0; return b; } return lFx(fx, t, b, fxH, fxL, fxC, q);
  }

  // ================= 画面 =================
  int pick(double now, double *t0) {
    *t0 = 0; if (calib) return SC_CALIB; if (bootAt >= 0) { if (now - bootAt < 3.4 || shot == 15) { *t0 = bootAt; return SC_BOOT; } bootAt = -1; }
    if (off) return SC_OFF; if (night) return SC_NIGHT; if (ask) return SC_ASK; if (err) return SC_ERR; if (talk) return SC_TALK;
    if (toast) { if (now - toastT < toastD || (shot == 6 || shot == 7 || shot == 13)) { *t0 = toastT; return toast; } toast = 0; }
    if (page) return SC_QUOTA + page - 1; if (parked) return SC_HOME; return ai == AI_THINK ? SC_THINK : ai == AI_ACT ? SC_ACT : SC_HOME;
  }
  void draw(int s, float t, double now) {
    char b[8];
    switch (s) {
      case SC_HOME: if (pet) man(t, 0, 8); else cloud(120, 118, 92, t, C_IDLE, 1, now - pokeT); if (parked) orb(120, 26, 6 + 2 * br(t, 2.2f), AMBER); break;
      case SC_THINK: if (pet) man(t, 1, 5); else cloud(120, 118, 92, t, C_THINK); break;
      case SC_ACT: if (pet) man(t, 1, 8); else cloud(120, 118, 92, t, C_ACT, n); break;
      case SC_QUOTA: {
        if (week) txt(T_WEEK, 120, 46, INK, .6f); else unit("5", T_HOUR, 46, .6f);
        int v = lroundf((week ? w : q) * 100); snprintf(b, 8, "%d", v > 100 ? 100 : v < 0 ? 0 : v); float W = num(N84, 84, b, 108, 116, INK, 'c', !week && q < lowQ ? .55f + .45f * br(t, 1.8f) : 1);
        glyph(N24, lroundf(108 + W / 2 + 13), 146, INK, .6f); if (week) txt(T_R0 + rstDay, 120, 194, INK, .6f); else { char r[8]; snprintf(r, 8, "%d:%02d", rstMin / 60, rstMin % 60); unit(r, T_RESET, 194, .6f); } break; }
      case SC_FOCUS: {
        int r = run ? (int)ceil(span() * (1 - f)) : focusMin * 60; snprintf(b, 8, "%02d", r / 60); num(N108, 108, b, 120, 102, INK, 'c', run && pause ? .35f + .25f * br(t, 3) : 1);
        if (run && !pause) { snprintf(b, 8, "%02d", r % 60); if (brk) txt(T_REST, 120, 192, CORAL); else num(N26, 26, b, 120, 192, CORAL); } else txt(run ? T_PAUSE : T_PRESSRED, 120, 192, CORAL); break; }
      case SC_FISH: fish(t, now - feedT); break;
      case SC_CHASE: if (score) { txt(T_COMBO, 120, 48, INK, .6f); snprintf(b, 8, "%d", score > 99 ? 99 : score); num(N96, 96, b, 120, 126, INK); } else { orb(120, 96, 15 + 3 * br(t, 1.2f), PINK); txt(T_HITIT, 120, 176, INK); } break;
      case SC_ASK: {
        float k = danger ? beat(t, 1.5f) : br(t, 1.6f), h = danger ? fmaxf(demoHold, hold(1, now)) : 0, no = hold(0, now); int m = wait > 3 ? 3 : wait;
        for (int i = 0; i < m; i++) orb(120 + (i - (m - 1) / 2.f) * 30, 40, i ? 5 : 8.5f + 3 * k, AMBER, i ? .55f : .75f + .25f * k);
        txt(verb < 6 ? T_V0 + verb : T_V6 + verb - 6, 120, 96, INK); if (real && !danger && obj[0]) str(obj, 120, 146, INK, .6f, 212); else txt(danger || real ? T_LOOKPC : T_O0 + verb % 3, 120, 146, danger ? AMBER : INK, danger ? 1 : .6f);
        txt(T_NO, 16, 200, RED); txt(danger ? T_HOLD : T_YES, 224, 200, GREEN);
        if (danger) line(164, 224, 224, 224, GREEN, 3, .3f); if (h > 0) line(224, 224, 224 - 208 * h, 224, GREEN, 5); if (no > .3f) line(16, 224, 16 + 208 * no, 224, RED, 5); break; }
      case SC_OK: { float u = sm(.05f, .4f, t) * 139; mBegin(); if (u < 48) seg(72, 124, 72 + 34 * u / 48, 124 + 34 * u / 48, 11); else { seg(72, 124, 106, 158, 11); seg(106, 158, 106 + 64 * (u - 48) / 91, 158 - 70 * (u - 48) / 91, 11); } mEnd(GREEN, 1 - sm(.7f, .95f, t)); break; }
      case SC_NO: { float k = sm(.05f, .22f, t), j = sm(.18f, .36f, t), x = sinf(t * 38) * 5 * expf(-t * 9); mBegin(); seg(84 + x, 84, 84 + 72 * k + x, 84 + 72 * k, 11); if (j > 0) seg(156 + x, 84, 156 - 72 * j + x, 84 + 72 * j, 11); mEnd(RED, 1 - sm(.65f, .88f, t)); break; }
      case SC_STOP: { float W = t < .12f ? 1 : 1 - sm(.12f, .42f, t); if (t < .5f) line(120 - 104 * W, 118, 120 + 104 * W, 118, t < .12f ? WHITE : RED, t < .12f ? 9 : 4); else txt(T_STOPPED, 120, 118, INK, sm(.5f, .75f, t)); break; }
      case SC_TALK: for (int i = 0; i < 7; i++) { int d = abs(i - 3); float h = 16 + 54 * (.5f + .5f * sinf(TAU * (t * 1.05f - d / 8.f))) * (1 - d * .17f), x = 120 + (i - 3) * 25; line(x, 98 - h / 2, x, 98 + h / 2, VIOLET, 9, 1 - d * .13f); } txt(T_RELEASE, 120, 192, INK, .6f); break;
      case SC_DONE: { if (pet) { man(t, 3, 12); break; } float a = sm(.75f, 1.15f, t); cloud(120, 118 - 34 * a, 92 - 40 * a, t, C_DONE); txt(mins >= 10 ? T_BIGDONE : T_DONE, 120, 164, INK, a); snprintf(b, 8, "%d", mins); unit(b, T_MIN, 210, a * .6f); break; }
      case SC_ERR: cloud(120, 76, 64, t, C_ERR); txt(T_ERR, 120, 162, INK); txt(T_SEEPC, 120, 206, RED); break;
      case SC_OFF: { float d = 26 + 10 * br(t, 2.4f); ring(120 - d, 96, 15, 4, INK, .55f); ring(120 + d, 96, 15, 4, INK, .55f); txt(T_OFFLINE, 120, 170, INK, .7f); break; }
      case SC_NIGHT: num(N58, 58, clock, 120, 96, INK, 'c', .34f); cloud(120, 176, 70, t, C_SLEEP); break;
      case SC_BOOT: boot(t); break;
      case SC_CALIB: txt(T_CALIB, 120, 60, INK); txt(T_CALRED, 16 + 45, 200, RED); txt(T_CALSIL, 224 - 45, 200, GREEN); line(120, 150, 120, 100, INK, 6); line(120, 100, 104, 118, INK, 6); line(120, 100, 136, 118, INK, 6); break;
    }
  }
  static void man(float t, int row, int fps) {   // 像素人：48×48 放大 4.5 倍
    const uint8_t *p = MAN + (row * 24 + (int)(t * fps) % 24) * 2304;
    for (int y = 0; y < 216; y++) for (int x = 0; x < 216; x++) { int k = p[y * 2 / 9 * 48 + x * 2 / 9]; if (k) mixPx(x + 12, y + 8, {MANP[k][0], MANP[k][1], MANP[k][2]}, MANP[k][3] + 1); }
  }
  static void boot(float t) {
    float k = sm(.2f, 1.7f, t), a = sm(0, .4f, t); int dx = (120 + (1 - k) * 150) * 16, dy = (98 - (1 - k) * 26) * 16, A = A8(a);
    static const struct { int p; RGB c; int a; } G[4] = {{0, {255,243,216}, 256}, {51, {255,207,134}, 256}, {115, {255,154,74}, 85}, {256, {255,154,74}, 0}};
    for (int j = 9; j < 188; j++) for (int i = 31; i < 210; i++) {
      int x = i - 120, y = j - 98, d2 = x * x + y * y; if (d2 >= 7744) continue; int X = i * 16 + 8 - dx, Y = j * 16 + 8 - dy, D = X * X + Y * Y, m = 256;
      if (D < 870 * 870) continue; if (D < 890 * 890) m = (isq(D) - 870) * 12;
      int u = d2 <= 2500 ? 0 : (isq(d2 << 8) - 800) * 256 / 608, s = u < 51 ? 0 : u < 115 ? 1 : 2; int f = (u - G[s].p) * 256 / (G[s + 1].p - G[s].p); if (f < 0) f = 0;
      auto l = [&](int a, int b) { return a + ((b - a) * f >> 8); };
      mixPx(i, j, {l(G[s].c.r, G[s + 1].c.r), l(G[s].c.g, G[s + 1].c.g), l(G[s].c.b, G[s + 1].c.b)}, (l(G[s].a, G[s + 1].a) * A >> 8) * m >> 8);
    }
    float f = gs((t - 1.75f) / .22f); if (f > .02f) orb(159, 59, 13 * f + .1f, GOLD, f); txt(T_NAME, 120, 204, INK, sm(1.9f, 2.5f, t));
  }
  static void fish(float t, float feed) {
    static const int sx[5] = {22, 40, 196, 212, 226}, sh_[5] = {70, 44, 58, 92, 40};
    for (int i = 0; i < 5; i++) { mBegin(); float px = 0, py = 0; for (int k = 0; k <= 8; k++) { float x = fminf(228, fmaxf(12, sx[i] + sinf(t * .8f + i + k * .5f) * k * .9f)), y = 226 - sh_[i] * k / 8.f; if (k) seg(px, py, x, y, 3); px = x; py = y; } mEnd({47,174,140}, .42f, true); }
    for (int i = 0; i < 6; i++) { float u = fmodf(t * .11f + i / 6.f, 1); ring(60 + i * 24 + sinf(t + i) * 5, 222 - u * 200, 3 + i % 3, 2, {191,233,255}, .4f * sinf(u * TAU / 2), true); }
    static const struct { RGB a, b; float L, p; } F[3] = {{{255,244,230}, {255,90,54}, 74, 0}, {{255,233,201}, {255,198,122}, 58, 2.2f}, {{233,246,255}, {108,196,255}, 48, 4.3f}};
    float k = feed > 3 ? 0 : sm(0, .5f, feed) * (1 - sm(1.8f, 3, feed));
    for (int i = 0; i < 3; i++) {
      auto P = [&](float q) { float w = q * (.42f + i * .03f) + F[i].p; return P2{(120 + 54 * sinf(w)) * (1 - k) + (120 + (i - 1) * 40) * k, (112 + (i - 1) * 46 + 14 * sinf(w * 1.7f + i)) * (1 - k) + (66 + i * 16) * k}; };
      P2 A = P(t), Z = P(t + .05f); koi(A.x, A.y, k > .6f ? -1.2f - i * .35f : atan2f(Z.y - A.y, Z.x - A.x), F[i].L, t + i, F[i].a, F[i].b);
    }
    if (feed < 2) for (int i = 0; i < 5; i++) orb(96 + i * 12, 14 + feed * 26 + i * 3, 2.2f, GOLD, 1 - sm(1.1f, 2, feed));
  }
};

struct Cfg { uint8_t order[5], cnt, focus, rest, pet, park, low; int bri; C3 warm; RGB tint[2]; };
