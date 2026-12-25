#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "../Source/Dsp.h"
using namespace rp;
static int fails = 0;
int main() {
  for (double fs : {44100.0, 48000.0, 96000.0})
    for (int p = 0; p < numPresets; ++p) {
      float v[NumParams]; applyPreset(presets[p], v);
      Engine e; e.prepare(fs); float peak = 0, tail = 0; bool finite = true;
      const int total = (int) (fs * 25);
      std::vector<float> L(512), R(512);
      for (int pos = 0; pos < total; pos += 512) {
        for (int i = 0; i < 512; ++i) L[i] = R[i] = pos < fs / 2 ? (std::rand() / (float) RAND_MAX) * 1.6f - 0.8f : 0.f;
        e.process(L.data(), R.data(), 512, v);
        for (int i = 0; i < 512; ++i) {
          finite &= std::isfinite(L[i]) && std::isfinite(R[i]);
          peak = std::max(peak, std::abs(L[i]));
          if (pos > total - fs) tail = std::max(tail, std::abs(L[i]));
        }
      }
      if (!finite || peak > 1.0f || tail > 0.001f) { ++fails; printf("FALLO %s fs=%.0f peak=%f tail=%f\n", presets[p].name, fs, peak, tail); }
    }
  // tiempos de caída por tipo (impulso, 100% wet) y coste de CPU
  for (int t = 0; t < 8; ++t) {
    float v[NumParams]; defaults(v); v[Type] = (float) t; v[Mix] = 100; v[Decay] = 2; v[Damping] = 0;
    Engine e; e.prepare(48000);
    std::vector<float> L(48000 * 6, 0.f), R = L; L[0] = R[0] = 0.8f;
    const auto t0 = std::chrono::steady_clock::now();
    e.process(L.data(), R.data(), (int) L.size(), v);
    const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
    std::vector<double> edc(L.size() + 1, 0);
    for (int i = (int) L.size() - 1; i >= 0; --i) edc[i] = edc[i + 1] + L[i] * L[i];
    int a = -1, b = -1;
    for (int i = 0; i < (int) L.size(); ++i) { const double d = 10 * std::log10(edc[i] / edc[0]); if (a < 0 && d < -5) a = i; if (b < 0 && d < -35) b = i; }
    printf("%-18s RT60=%.2fs (pedido 2.00)  CPU=%.2f%% de un núcleo\n", typeNames[t], (b - a) / 48000.0 * 2, secs / 6 * 100);
  }
  // cambios bruscos de todos los parámetros
  float v[NumParams]; Engine e; e.prepare(48000); float L[64], R[64];
  for (int it = 0; it < 20000; ++it) {
    if (it % 50 == 0) for (int i = 0; i < NumParams; ++i) v[i] = info[i].min + (info[i].max - info[i].min) * (std::rand() / (float) RAND_MAX);
    for (int i = 0; i < 64; ++i) L[i] = R[i] = 0.5f * std::sin((it * 64 + i) * 0.03f);
    e.process(L, R, 64, v);
    for (float x : L) if (!std::isfinite(x) || std::abs(x) > 1.0f) { printf("FALLO estrés\n"); return 1; }
  }
  printf("fallos: %d\n", fails); return fails != 0;
}
