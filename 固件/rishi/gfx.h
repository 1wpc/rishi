// 日蚀绘图：240×240 RGB565，全部用整数或查表，因为 ESP32-C6 没有浮点硬件。
// 不依赖 Arduino，电脑上也能编译，方便和定稿界面对比（见 ../源文件/sim.cpp）。
#pragma once
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include "glyphs.h"
#ifndef HOT
#define HOT
#endif
#define TAU 6.2831853f
struct RGB { int r, g, b; };
static const RGB INK{245,239,230}, ICE{108,196,255}, AMBER{255,171,46}, GREEN{77,240,138}, RED{255,84,73}, VIOLET{167,123,255}, GOLD{255,215,154}, CORAL{255,143,107}, PINK{255,111,163}, WHITE{255,255,255};

static inline float cl(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
static inline float sm(float a, float b, float x) { x = cl((x - a) / (b - a)); return x * x * (3 - 2 * x); }
static inline float br(float t, float T) { return .5f - .5f * cosf(TAU * t / T); }
static inline float gs(float x) { return expf(-x * x); }

static uint16_t *fb;        // 当前画布
static uint8_t *cov;        // 240×240 覆盖率蒙版
static uint8_t sq8[1025];   // sqrt(i/1024)*255
static int16_t sinT[1024];  // Q12
static const uint8_t BAYER[16] = {0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};

static inline void put(int x, int y, int r, int g, int b) {  // 带抖动，暗部渐变不出现色带
  int d = BAYER[(y & 3) * 4 + (x & 3)];
  r += d >> 1; g += d >> 2; b += d >> 1;
  if (r > 255) r = 255; if (g > 255) g = 255; if (b > 255) b = 255;
  fb[y * 240 + x] = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3;
}
static inline RGB get(int x, int y) { uint16_t p = fb[y * 240 + x]; return {(p >> 11) * 255 / 31, (p >> 5 & 63) * 255 / 63, (p & 31) * 255 / 31}; }
// a: 0..256；add=true 为叠加发光
static inline void mixPx(int x, int y, RGB c, int a, bool add = false) {
  uint16_t p = fb[y * 240 + x];
  if (!p) { put(x, y, c.r * a >> 8, c.g * a >> 8, c.b * a >> 8); return; }
  RGB q = get(x, y); int k = add ? 256 : 256 - a;
  put(x, y, (q.r * k + c.r * a) >> 8, (q.g * k + c.g * a) >> 8, (q.b * k + c.b * a) >> 8);
}
static inline int A8(float a) { return (int)(cl(a) * 256 + .5f); }

// ---- 字形 ----
static void glyph(int id, int x, int y, RGB c, float al) {
  int a = A8(al); if (!a) return;
  const Glyph &g = GL[id]; const uint8_t *d = GD + g.off; int st = (g.w + 1) >> 1;
  for (int j = 0; j < g.h; j++, d += st) { int Y = y + g.oy + j; if (Y < 0 || Y > 239) continue;
    for (int i = 0; i < g.w; i++) { int v = i & 1 ? d[i >> 1] & 15 : d[i >> 1] >> 4; int X = x + g.ox + i; if (v && X >= 0 && X < 240) mixPx(X, Y, c, a * v * 17 >> 8); } }
}
static inline void txt(int id, float x, float y, RGB c, float a = 1) { glyph(id, lroundf(x), lroundf(y), c, a); }
static float numW(const char *s, float k) { float q = -3.6f; for (; *s; s++) q += (*s == ':' ? 2 : 10) + 3.6f; return q * k; }
static float num(int set, int h, const char *s, float x, float y, RGB c, char al = 'c', float a = 1) {
  float k = h / 16.f, w = numW(s, k), X = al == 'c' ? x - w / 2 - (s[0] == '1' ? 1.6f * k : 0) : x;
  for (; *s; s++) { glyph(set + (*s == ':' ? 10 : *s - '0'), lroundf(X), lroundf(y), c, a); X += ((*s == ':' ? 2 : 10) + 3.6f) * k; }
  return w;
}
// 英文和符号：居中，太长就截断加两个点
static void str(const char *s, float x, float y, RGB c, float a, int maxW) {
  auto adv = [](char ch) { return ch > 32 && ch < 127 ? GL[T_A33 + ch - 33].adv + 1 : 7; }; int n = 0, w = 0, dots = 2 * adv('.'); while (s[n]) w += adv(s[n++]);
  bool cut = w > maxW; if (cut) while (n && w + dots > maxW) w -= adv(s[--n]);
  int X = lroundf(x - (w + (cut ? dots : 0)) / 2.f); auto put = [&](char ch) { if (ch > 32 && ch < 127) glyph(T_A33 + ch - 33, X, lroundf(y), c, a); X += adv(ch); };
  for (int i = 0; i < n; i++) put(s[i]); if (cut) { put('.'); put('.'); }
}
static void unit(const char *n, int t, float y, float a) {
  float w = numW(n, 21 / 16.f), x = 120 - (w + 9 + GL[t].adv) / 2;
  num(N21, 21, n, x, y, INK, 'l', a); txt(t, x + w + 9, y, INK, a);
}

// ---- 光点：白芯、实色、外晕 ----
static void orb(float x, float y, float r, RGB c, float al = 1) {
  float R = r * 2.1f; int a = A8(al); if (R < 1 || !a) return;
  int x0 = fmaxf(0, x - R), x1 = fminf(239, x + R + 1), y0 = fmaxf(0, y - R), y1 = fminf(239, y + R + 1), K = (int)(1024 * 256 / (R * R)), cx = x * 16, cy = y * 16;
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
    int dx = i * 16 + 8 - cx, dy = j * 16 + 8 - cy, d2 = ((dx * dx + dy * dy) >> 8) * K >> 8; if (d2 >= 1024) continue;
    int u = sq8[d2], v; RGB q = c;
    if (u < 71) { int m = u * 256 / 71; q = {255 + ((c.r - 255) * m >> 8), 255 + ((c.g - 255) * m >> 8), 255 + ((c.b - 255) * m >> 8)}; v = 256; }
    else if (u < 122) v = 256; else if (u < 133) v = 256 - (u - 122) * 171 / 11; else v = 85 * (255 - u) / 122;
    mixPx(i, j, q, v * a >> 8);
  }
}

// ---- 蒙版：先算覆盖率，再一次上色，接头处不会叠亮 ----
struct Box { int x0, y0, x1, y1; };
static Box bx;
static void mBegin() { bx = {240, 240, -1, -1}; }
static void mGrow(int x0, int y0, int x1, int y1) {
  x0 = x0 < 0 ? 0 : x0; y0 = y0 < 0 ? 0 : y0; x1 = x1 > 239 ? 239 : x1; y1 = y1 > 239 ? 239 : y1;
  if (x0 < bx.x0) bx.x0 = x0; if (y0 < bx.y0) bx.y0 = y0; if (x1 > bx.x1) bx.x1 = x1; if (y1 > bx.y1) bx.y1 = y1;
}
static void mEnd(RGB c, float al, bool add = false) {
  int a = A8(al);
  for (int j = bx.y0; j <= bx.y1; j++) { uint8_t *m = cov + j * 240; for (int i = bx.x0; i <= bx.x1; i++) if (m[i]) { if (a) mixPx(i, j, c, a * (m[i] + 1) >> 8, add); m[i] = 0; } }
}
static inline int isq(uint32_t v) { uint32_t r = 0, b = 1u << 30; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
static void seg(float ax, float ay, float bx_, float by_, float w) {
  float L = hypotf(bx_ - ax, by_ - ay), ux = L > .01f ? (bx_ - ax) / L : 1, uy = L > .01f ? (by_ - ay) / L : 0, h = w / 2 + 1;
  int x0 = fmaxf(0, fminf(ax, bx_) - h), x1 = fminf(239, fmaxf(ax, bx_) + h), y0 = fmaxf(0, fminf(ay, by_) - h), y1 = fminf(239, fmaxf(ay, by_) + h);
  if (x1 < x0 || y1 < y0) return; mGrow(x0, y0, x1, y1);
  int UX = ux * 4096, UY = uy * 4096, AX = ax * 16, AY = ay * 16, LL = L * 16, H = w * 8;   // 1/16 像素
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
    int dx = i * 16 + 8 - AX, dy = j * 16 + 8 - AY, p = abs(dx * UY - dy * UX) >> 12; if (p >= H + 8) continue;
    int q = (dx * UX + dy * UY) >> 12, o = q < 0 ? -q : q > LL ? q - LL : 0, d = o ? isq(o * o + p * p) : p, v = (H + 8 - d) * 16;
    if (v <= 0) continue; if (v > 255) v = 255; uint8_t &m = cov[j * 240 + i]; if (v > m) m = v;
  }
}
static void line(float ax, float ay, float bx_, float by_, RGB c, float w, float a = 1) { mBegin(); seg(ax, ay, bx_, by_, w); mEnd(c, a); }
static void ring(float cx, float cy, float r, float w, RGB c, float al, bool add = false) {
  float R = r + w / 2 + 1; int a = A8(al), H = w * 8, RR = r * 16, CX = cx * 16, CY = cy * 16;
  for (int j = fmaxf(0, cy - R); j <= fminf(239, cy + R); j++) for (int i = fmaxf(0, cx - R); i <= fminf(239, cx + R); i++) {
    int dx = i * 16 + 8 - CX, dy = j * 16 + 8 - CY, v = (H + 8 - abs(isq(dx * dx + dy * dy) - RR)) * 16; if (v <= 0) continue;
    mixPx(i, j, c, a * (v > 255 ? 256 : v) >> 8, add);
  }
}
// 多边形填进蒙版（每行 4 条子扫描线）
struct P2 { float x, y; };
static void poly(const P2 *p, int n) {
  float lo = 1e9, hi = -1e9; for (int i = 0; i < n; i++) { lo = fminf(lo, p[i].y); hi = fmaxf(hi, p[i].y); }
  int y0 = fmaxf(0, floorf(lo)), y1 = fminf(239, hi); static int X[64], Y[64]; for (int i = 0; i < n; i++) { X[i] = p[i].x * 256; Y[i] = p[i].y * 256; }
  for (int j = y0; j <= y1; j++) for (int s = 0; s < 4; s++) {
    int yy = j * 256 + 32 + s * 64, xs[16], k = 0;
    for (int i = 0; i < n && k < 16; i++) { int q = i + 1 == n ? 0 : i + 1, a = Y[i], b = Y[q]; if ((a <= yy) != (b <= yy)) xs[k++] = X[i] + (int)((int64_t)(X[q] - X[i]) * (yy - a) / (b - a)); }
    for (int i = 1; i < k; i++) for (int q = i; q && xs[q] < xs[q - 1]; q--) { int t = xs[q]; xs[q] = xs[q - 1]; xs[q - 1] = t; }
    for (int i = 0; i + 1 < k; i += 2) { int a = xs[i], b = xs[i + 1]; if (a < 0) a = 0; if (b > 61439) b = 61439; if (b <= a) continue; mGrow(a >> 8, j, b >> 8, j);
      for (int x = a >> 8; x <= b >> 8; x++) { int l = a > x * 256 ? a - x * 256 : 0, r = b < x * 256 + 256 ? b - x * 256 : 256, v = cov[j * 240 + x] + ((r - l) >> 2); cov[j * 240 + x] = v > 255 ? 255 : v; } }
  }
}

// ---- 流体云：融球场的整数版，公式与 ui.js 一致 ----
enum { C_IDLE, C_THINK, C_ACT, C_DONE, C_ERR, C_SLEEP };
static RGB TINT[7][2] = {{{255,241,220},{143,180,255}},{{127,208,255},{74,107,255}},{{143,220,255},{63,125,255}},{{255,246,220},{255,196,94}},{{255,122,107},{196,22,42}},{{169,184,232},{76,90,154}},{{255,211,224},{255,111,163}}};
#define GN 96
static uint8_t (*grid)[3];
static uint16_t eRim[1024], eHalf[1024], eEdge[256], eGlow[256], pw10[257], nrm[257], eSpec[1024];  // Q12
static void gfxInit() {
  for (int i = 0; i < 1025; i++) sq8[i] = lroundf(sqrtf(i / 1024.f) * 255);
  for (int i = 0; i < 1024; i++) { sinT[i] = lroundf(sinf(i * TAU / 1024) * 4096); float h = i / 256.f; eRim[i] = 4096 * gs(h / .42f); eHalf[i] = 4096 * expf(-h * .5f); eSpec[i] = 4096 * gs((h - .75f) / .4f); }
  for (int i = 0; i < 256; i++) { float h = i / 512.f; eEdge[i] = 4096 * .6f * gs(h / .045f); eGlow[i] = 4096 * .1f * expf(-7 * h); }
  for (int i = 0; i < 257; i++) { pw10[i] = 4096 * powf(i / 256.f, 10); nrm[i] = 4096 / sqrtf(1 + (i / 256.f) * (i / 256.f)); }
}
static inline int sn(int p) { return sinT[(p >> 6) & 1023]; }        // 相位：65536 = 一圈
#define PH(x) ((int)(int64_t)llroundf(fmodf((x) / TAU, 1.f) * 65536))
#define QM(a, b) ((int)((a) * (b)) >> 12)
HOT static void cloud(float cx, float cy, float R, float t, int mode, int n = 1, float poke = -1) {
  float B[16][3]; int nb = 0; float fl = 1, gain = 1; int tint = mode;
  auto ad = [&](float x, float y, float r) { if (nb < 16) { B[nb][0] = x; B[nb][1] = y; B[nb++][2] = r; } };
  const int N = mode == C_ACT && n > 1 ? 80 : GN;   // 球多时少算一些格子
  float sp = t * (mode == C_THINK ? 2.2f : mode == C_ACT ? 2.6f : mode == C_DONE ? 1.6f : mode == C_SLEEP ? .4f : .9f);
  if (mode == C_IDLE) {
    float k = 0; if (poke >= 0 && poke < 1) { k = cosf(poke * 11) * expf(-poke * 3.4f) * .34f; tint = 6; }
    for (int i = 0; i < 4; i++) { float x = .25f * sinf(t * .5f + i * 1.9f), y = .22f * cosf(t * .42f + i * 2.3f), r = .36f + .05f * sinf(t * .6f + i); ad(x * (1 + k * 2) + (i - 1.5f) * k * .35f, y * (1 - k), r); }
  } else if (mode == C_THINK) for (int i = 0; i < 5; i++) { float a = t * 1.1f + i * TAU / 5, s = .18f * sinf(t * 1.7f); ad(.42f * cosf(a) * (1 + s), .42f * sinf(a) * (1 - s), .23f + .05f * sinf(t * 1.57f + i * 2.5f)); }
  else if (mode == C_ACT) { ad(0, 0, .4f + .02f * sinf(t * 3)); for (int j = 0; j < n; j++) { float a = ((t / 2.4f + (float)j / n) * 360 - 123.75f) * TAU / 360; for (int k = 0; k < 4; k++) { float b = a - k * .24f; ad(.68f * sinf(b), -.68f * cosf(b), .17f - .032f * k); } } }
  else if (mode == C_DONE) { float k = t < .3f ? sm(0, .3f, t) * -.1f : expf(-(t - .3f) * 1.5f) * sm(.3f, .55f, t) * .66f; gain = 1 + gs((t - .4f) / .2f) * .8f; ad(0, 0, .3f); for (int i = 0; i < 8; i++) { float a = i * TAU / 8 + t * .7f; ad((.2f + k) * cosf(a), (.2f + k) * sinf(a), .2f); } }
  else if (mode == C_ERR) for (int i = 0; i < 6; i++) { float a = i * TAU / 6 + .4f, d = .56f + .03f * sinf(t * 1.4f + i * 2); ad(d * cosf(a) * (i % 2 ? .8f : 1.05f), d * sinf(a) * .86f, .13f + .05f * (i % 3)); }
  else { fl = 2.3f; gain = .5f; for (int i = 0; i < 4; i++) ad((i - 1.5f) * .32f, .03f * sinf(t * .7f + i), .3f + .03f * sinf(t * .8f)); }
  int bX[16], bY[16], bR[16]; for (int i = 0; i < nb; i++) { bX[i] = B[i][0] * 4096; bY[i] = B[i][1] * 4096; bR[i] = B[i][2] * B[i][2] * 4096; }
  int FL = fl * 256, WX = cosf(t * .5f) * 4096, WY = sinf(t * .5f) * 4096, LX = -.5f * 4096, LY = -.75f * 4096, GA = gain * 256, pSp = PH(sp * .5f), pSp2 = PH(sp * .6f), pSp3 = PH(sp * .35f);
  RGB A = TINT[tint][0], Z = TINT[tint][1]; static int cS[GN]; const int k1 = 65536 / TAU;   // 弧度(Q12) → 相位：*k1>>12
  for (int i = 0; i < N; i++) { float x = (i + .5f) * 2.6f / N - 1.3f; cS[i] = .22f * sinf(2.4f * x - sp * .8f) * 4096; }
  uint8_t *o = grid[0]; static bool live[GN / 4]; static int xs[GN + 1]; const int CE = 10650 / N; for (int i = 0; i <= N; i++) xs[i] = ((2 * i + 1) * 5325 - 5325 * N) / N;
  auto near_ = [&](int x, int y) { int f = 0; for (int q = 0; q < nb; q++) { int dx = abs(x - bX[q]) - CE * 3 / 2 - 4, dy = (abs(y - bY[q]) - CE * 3 / 2 - 4) * FL >> 8; if (dx < 0) dx = 0; if (dy < 0) dy = 0; int D = QM(dx, dx) + QM(dy, dy); if (D <= bR[q]) return true; f += (bR[q] << 12) / D; } return f > 2252; };   // 块内最近处的场强上界
  for (int j = 0; j < N; j++) {
    float yf = (j + .5f) * 2.6f / N - 1.3f; int y = yf * 4096, rS = .22f * sinf(2.1f * yf + sp) * 4096, dY[16], dY2[16];
    for (int q = 0; q < nb; q++) { dY[q] = (y - bY[q]) * FL >> 8; dY2[q] = QM(dY[q], dY[q]); }
    for (int i = 0; i < N; i++, o += 3) {
      if (!(i & 3)) { if (!(j & 3)) live[i >> 2] = near_(xs[i + 1] + CE / 2, y + CE * 3 / 2); if (!live[i >> 2]) { memset(o, 0, 12); i += 3; o += 9; continue; } }   // 整块 4×4 都空就跳过
      int x = xs[i], f = 0, V[16], I[16];
      for (int q = 0; q < nb; q++) { int dx = x - bX[q], D = QM(dx, dx) + dY2[q]; if (D < 64) D = 64; unsigned inv = (1u << 26) / (unsigned)D; I[q] = inv; f += V[q] = (int)((int64_t)bR[q] * inv >> 14); }
      o[0] = o[1] = o[2] = 0; int h = f - 4096; if (h < -1843) continue;
      int64_t gx = 0, gy = 0; for (int q = 0; q < nb; q++) { int g = (int)((int64_t)V[q] * I[q] >> 14); gx += (int64_t)g * (x - bX[q]); gy += (int64_t)g * dY[q]; }
      int64_t ax = gx < 0 ? -gx : gx, ay = gy < 0 ? -gy : gy, mx = ax > ay ? ax : ay; int sh = mx > 0x3fffff ? 42 - __builtin_clzll(mx) : 0;
      int a = ax >> sh, b = ay >> sh, big = a > b ? a : b, sml = a > b ? b : a, r = big ? (sml << 8) / big : 0, N1 = nrm[r], N2 = N1 * r >> 8, nx = a > b ? N1 : N2, ny = a > b ? N2 : N1; if (gx < 0) nx = -nx; if (gy < 0) ny = -ny;
      int m = 2048 + ((nx * (WX >> 1) + ny * (WY >> 1)) >> 12), L, S = 0;
      if (h >= 0) {
        int hi = h >> 4; if (hi > 1023) hi = 1023; int nl = (nx * LX + ny * LY) >> 12, lit = 2048 + nl * 569 / 1024;
        L = 287 + QM(eRim[hi], 1434 + QM(3072, lit)); if (ny > 0) L += QM(QM(492, ny), eHalf[hi]);
        int e1 = x + rS, e2 = y + cS[i];
        int w = sn((int)((int64_t)e1 * 12698 * k1 >> 24) + pSp) + sn((int)((int64_t)e2 * 14746 * k1 >> 24) - pSp2 + (int)((int64_t)e1 * 6144 * k1 >> 24)), v2 = sn((int)((int64_t)(e1 - e2) * 10650 * k1 >> 24) + pSp3);
        int p = 4096 - abs(w) * 5 / 4, q = 4096 - abs(w + v2 * 9 / 10) * 11 / 5, g = 0; if (p > 0) g += QM(QM(p, p), 1393); if (q > 0) g += QM(QM(q, q), 819); int hh = h * 8 / 5; L += hh < 4096 ? QM(g, hh) : g;
        m = m * 3 / 5 + 819 + v2 * 3 / 10; m = m < 0 ? 0 : m > 4096 ? 4096 : m; if (nl > 0) S = QM(pw10[nl > 4096 ? 256 : nl >> 4], eSpec[hi]);
      } else { int hi = -h >> 3; L = (hi > 255 ? 0 : eEdge[hi]) + (hi > 255 ? 0 : eGlow[hi]); }
      auto ch = [&](int a, int z) { int v = ((z + QM(a - z, m)) * L + 255 * S) >> 12; v = v * GA >> 8; return v > 255 ? 255 : v; };
      o[0] = ch(A.r, Z.r); o[1] = ch(A.g, Z.g); o[2] = ch(A.b, Z.b);
    }
  }
  // 放大到屏幕，双线性插值；红蓝打包在一个整数里一起算
  float W = R * 2.6f; int st = N / W * 65536, x0 = ceilf(cx - R * 1.3f), y0 = ceilf(cy - R * 1.3f), sx0 = ((x0 + .5f - (cx - R * 1.3f)) * N / W - .5f) * 65536, sy = ((y0 + .5f - (cy - R * 1.3f)) * N / W - .5f) * 65536;
  while (x0 < 0 || sx0 < 0) { x0++; sx0 += st; }
  static uint32_t rb[GN], gg[GN]; const int lim = (N - 1) * 65536;
  for (int Y = y0; Y < 240 && sy < lim; Y++, sy += st) {
    if (Y < 0 || sy < 0) continue; const uint8_t *a = grid[(sy >> 16) * N], *b = a + N * 3; uint32_t v = sy >> 8 & 255, w = 256 - v, any = 0;
    for (int i = 0; i < N; i++, a += 3, b += 3) { rb[i] = (((uint32_t)a[0] << 16 | a[2]) * w + ((uint32_t)b[0] << 16 | b[2]) * v) >> 8 & 0xFF00FF; gg[i] = (a[1] * w + b[1] * v) >> 8; any |= rb[i] | gg[i]; }
    if (!any) continue; uint16_t *o = fb + Y * 240; const uint8_t *by = BAYER + (Y & 3) * 4;
    for (int X = x0, sx = sx0; X < 240 && sx < lim; X++, sx += st) {
      int q = sx >> 16; uint32_t p = rb[q], n = rb[q + 1], g = gg[q], h = gg[q + 1]; if (!(p | n | g | h)) continue;
      uint32_t u = sx >> 8 & 255, z = 256 - u; p = (p * z + n * u) >> 8 & 0xFF00FF; g = (g * z + h * u) >> 8;
      if (o[X]) { mixPx(X, Y, {(int)(p >> 16), (int)g, (int)(p & 255)}, 256, true); continue; }
      uint32_t d = by[X & 3]; p += (d >> 1) * 0x10001; g += d >> 2; uint32_t ov = p & 0x01000100; p |= ov - (ov >> 8); if (g > 255) g = 255;
      o[X] = (p >> 8 & 0xF800) | (g & 0xFC) << 3 | (p >> 3 & 31);
    }
  }
}

// ---- 锦鲤 ----
static void koi(float x, float y, float a, float L, float t, RGB ca, RGB cb) {
  float ca_ = cosf(a), sa = sinf(a); auto W = [&](float u) { return sinf(t * 5 - u * 3.4f) * L * .1275f * u * u; };
  auto G = [&](float px, float py) { return P2{x + px * ca_ - py * sa, y + px * sa + py * ca_}; };
  auto rad = [&](float u) { return L * .155f * sqrtf(fmaxf(0, sinf(TAU / 2 * powf(cl(u + .03f), .62f)))); };
  auto paint = [&](float al) { int gx = -ca_ * 65536 / (1.25f * L), gy = -sa * 65536 / (1.25f * L), a8 = A8(al), X0 = x, Y0 = y;
    for (int j = bx.y0; j <= bx.y1; j++) for (int i = bx.x0; i <= bx.x1; i++) { uint8_t &m = cov[j * 240 + i]; if (!m) continue;
      int g = 18350 + (i - X0) * gx + (j - Y0) * gy; g = g < 0 ? 0 : g > 65536 ? 65536 : g; RGB c = cb; int v = 256;
      if (g < 36045) { int k = g * 256 / 36045; c = {ca.r + ((cb.r - ca.r) * k >> 8), ca.g + ((cb.g - ca.g) * k >> 8), ca.b + ((cb.b - ca.b) * k >> 8)}; } else v = 256 - (g - 36045) * 32 / 3686;
      mixPx(i, j, c, (v * a8 >> 8) * (m + 1) >> 8, true); m = 0; } };
  P2 p[40]; int n = 0;
  for (int i = 0; i <= 16; i++) { float u = i / 16.f; p[n++] = G(-L * (u - .35f), W(u) - rad(u)); } for (int i = 16; i >= 0; i--) { float u = i / 16.f; p[n++] = G(-L * (u - .35f), W(u) + rad(u)); }
  mBegin(); poly(p, n); paint(.95f);
  float ex = -L * .61f, ey = W(.96f), f = W(1.25f);
  auto quad = [&](P2 a, P2 c, P2 b) { for (int i = 0; i <= 6; i++) { float u = i / 6.f, v = 1 - u; p[n++] = G(v * v * a.x + 2 * u * v * c.x + u * u * b.x, v * v * a.y + 2 * u * v * c.y + u * u * b.y); } };
  for (int s = -1; s <= 1; s += 2) {
    n = 0; P2 tip{ex - L * .42f, f + s * L * .2f}; quad({ex, ey}, {ex - L * .2f, ey + s * L * .05f}, tip); quad(tip, {ex - L * .24f, f * .6f}, {ex, ey}); mBegin(); poly(p, n); paint(.55f);
    n = 0; P2 q{-L * .14f, s * L * (.26f + .04f * sinf(t * 3))}; quad({L * .12f, s * L * .1f}, {0, s * L * .32f}, q); quad(q, {-L * .04f, s * L * .14f}, {L * .02f, s * L * .1f}); mBegin(); poly(p, n); paint(.55f);
  }
}
