// 用固件自己的绘图和灯效代码生成 README 动图的原始帧（屏幕 + 灯环，不含外壳）。
// 编译：c++ -O2 -std=c++17 demo.cpp -o demo；用法：./demo <画面编号> <边长> <帧数> <帧率>，输出 RGB24。全部生成见 demo.sh
#include "../rishi/app.h"
#include <vector>
int main(int c, char **v) {
  int k = atoi(v[1]), W = atoi(v[2]), N = atoi(v[3]); float fps = atof(v[4]);
  fb = (uint16_t *)calloc(240 * 240, 2); cov = (uint8_t *)calloc(240 * 240, 1); grid = (uint8_t(*)[3])calloc(GN * GN, 3); gfxInit();
  Device d; double now = 20; float z = W / 2.f, R = W * .40f, sc = W * .44f, sg = W * .030f, s2 = W * .085f;   // R 灯环半径，sc 屏幕边长
  auto stage = [&](double t) {                                   // 编号 100 = 一次完整的任务
    static int st = -1; auto on = [&](int i, double at) { if (st < i && t >= at) { st = i; return true; } return false; };
    if (on(0, 0)) d.setAi(AI_THINK, now); if (on(1, 2.4)) d.setAi(AI_ACT, now); if (on(2, 4.6)) d.setAi(AI_ACT, now, 3);
    if (on(3, 6.8)) d.request(false, 0, now); if (on(4, 9.4)) d.down(1, now); if (on(5, 9.5)) d.up(1, now); if (on(6, 11.8)) d.finish(now, 26); };
  if (k < 100) { d.setShot(k, now); d.fx = k == 6 || k == 7 || k == 13 ? d.fx : 0; }
  std::vector<uint8_t> o(W * W * 3); std::vector<float> G(W * W * 12), H(W * W * 12);
  for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) for (int i = 0; i < 12; i++) {
    float a = (-123.75f + 22.5f * i) * TAU / 360, px = z + R * sinf(a), py = z - R * cosf(a), dx = x - px, dy = y - py, r = hypotf(x - z, y - z) - R;
    G[(y * W + x) * 12 + i] = 1.15f * expf(-(dx * dx + dy * dy) / (2 * sg * sg * 3.2f)) * expf(-r * r / (2 * sg * sg * .55f)); H[(y * W + x) * 12 + i] = .07f * expf(-(dx * dx + dy * dy) / (2 * s2 * s2)); }
  for (int n = 0; n < N; n++) {
    if (k == 100) stage(n / fps); d.tick(now, 1 / fps);
    Lamp L = d.lamp(now); double from; int s = d.pick(now, &from); memset(fb, 0, 115200); d.draw(s, now - from, now);
    for (int y = 0; y < W; y++) for (int x = 0; x < W; x++) {
      float q[3] = {0, 0, 0}; for (int i = 0; i < 12; i++) { float g = G[(y * W + x) * 12 + i] + H[(y * W + x) * 12 + i]; q[0] += L.v[i].r * g; q[1] += L.v[i].g * g; q[2] += L.v[i].b * g; }
      float u = (x + .5f - z + sc / 2) / sc * 240, w = (y + .5f - z + sc / 2) / sc * 240; uint8_t *p = &o[(y * W + x) * 3]; float e[3] = {0, 0, 0};
      if (u >= 0 && w >= 0 && u < 240 && w < 240) {               // 屏幕按面积缩小
        float h = 120 / sc; int a0 = fmaxf(0, u - h), a1 = fminf(239, u + h), b0 = fmaxf(0, w - h), b1 = fminf(239, w + h), m = 0;
        for (int b = b0; b <= b1; b++) for (int a = a0; a <= a1; a++, m++) { RGB t = get(a, b); e[0] += t.r; e[1] += t.g; e[2] += t.b; } for (float &f : e) f /= m; }
      for (int j = 0; j < 3; j++) p[j] = fminf(255, 255 * powf(1 - expf(-1.7f * q[j]), 1 / 2.2f) + e[j]); }
    fwrite(o.data(), 1, o.size(), stdout); now += 1 / fps;
  }
}
