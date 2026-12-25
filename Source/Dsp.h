#pragma once
// Motor de reverb: pre-delay -> reflexiones tempranas + difusores -> FDN de 8 líneas -> EQ -> anchura -> mezcla.
#include <algorithm>
#include <cmath>
#include <complex>
#include <vector>
#include "Params.h"

namespace rp {
constexpr double pi = 3.14159265358979323846;

struct Delay {
  std::vector<float> b; int mask = 0, w = 0;
  void prepare(int n) { int s = 8; while (s < n + 8) s <<= 1; b.assign((size_t) s, 0.f); mask = s - 1; w = 0; }
  void clear() { std::fill(b.begin(), b.end(), 0.f); }
  void push(float x) { b[(size_t) (w = (w + 1) & mask)] = x; }
  float at(int d) const { return b[(size_t) ((w - d) & mask)]; }
  float read(float d) const {               // interpolación Hermite, d >= 1
    const int i = (int) d; const float f = d - (float) i;
    const float a = at(i - 1), c = at(i), e = at(i + 1), g = at(i + 2);
    const float c1 = 0.5f * (e - a), c2 = a - 2.5f * c + 2.f * e - 0.5f * g, c3 = 0.5f * (g - a) + 1.5f * (c - e);
    return ((c3 * f + c2) * f + c1) * f + c;
  }
};

struct Coeffs {
  double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
  double magnitude(double f, double fs) const {
    const auto z = std::polar(1.0, -2.0 * pi * f / fs);
    return std::abs((b0 + b1 * z + b2 * z * z) / (1.0 + a1 * z + a2 * z * z));
  }
};
enum class Filter { HighPass, LowPass, Peak };
inline Coeffs design(Filter t, double f, double q, double db, double fs) {
  f = std::min(f, fs * 0.47);
  const double w = 2 * pi * f / fs, c = std::cos(w), al = std::sin(w) / (2 * q), A = std::pow(10.0, db / 40);
  double b0, b1, b2, a0 = 1 + al, a1 = -2 * c, a2 = 1 - al;
  if (t == Filter::LowPass)       { b0 = b2 = (1 - c) / 2; b1 = 1 - c; }
  else if (t == Filter::HighPass) { b0 = b2 = (1 + c) / 2; b1 = -(1 + c); }
  else { b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a2 = 1 - al / A; }
  return {b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0};
}
inline void eqCoeffs(const float* v, double fs, Coeffs* c) {
  c[0] = design(Filter::HighPass, v[LowCut], 0.707, 0, fs);
  c[1] = design(Filter::Peak, v[LowFreq], 0.7, v[LowGain], fs);
  c[2] = design(Filter::Peak, v[MidFreq], 0.8, v[MidGain], fs);
  c[3] = design(Filter::Peak, v[HighFreq], 0.7, v[HighGain], fs);
  c[4] = design(Filter::LowPass, v[HighCut], 0.707, 0, fs);
}

class Engine {
public:
  void prepare(double sampleRate) {
    fs = sampleRate;
    for (auto& d : pre) d.prepare(samples(210));
    for (auto& d : er)  d.prepare(samples(120));
    for (auto& d : fdn) d.prepare(samples(180));
    for (auto& ch : ap) for (auto& d : ch) d.prepare(samples(20));
    first = true; reset();
  }
  void reset() {
    for (auto& d : pre) d.clear();
    for (auto& d : er)  d.clear();
    for (auto& d : fdn) d.clear();
    for (auto& ch : ap) for (auto& d : ch) d.clear();
    for (auto& s : lp) s = 0;
    for (auto& ch : z) for (auto& f : ch) f[0] = f[1] = 0;
  }

  // v = NumParams valores en unidades reales. right puede ser igual a left (mono).
  void process(float* left, float* right, int n, const float* v) {
    const int wanted = std::clamp((int) std::lround(v[Type]), 0, 7);
    if (first) { std::copy(v, v + NumParams, s); type = wanted; }
    const float fast = coef(0.02), slow = coef(0.12);

    for (int i = 0; i < n; ++i) {
      if (ctl == 0) update(v);
      ctl = (ctl + 1) % block;

      // cambio de tipo: fundido a silencio, cambio y fundido de entrada (sin clics)
      const float step = (float) (1.0 / (0.015 * fs));
      if (wanted != type) { duck -= step; if (duck <= 0) { duck = 0; type = wanted; reset(); ctl = 0; update(v); ctl = 1; } }
      else duck = std::min(1.f, duck + step);

      const Character& k = chars[type];
      preNow += slow * (preTarget - preNow);
      mixNow += fast * (v[Mix] / 100.f - mixNow);
      levelNow += fast * (std::pow(10.f, v[Level] / 20.f) - levelNow);
      widthNow += fast * (v[Width] / 100.f - widthNow);
      earlyNow += fast * (v[Early] / 100.f - earlyNow);
      bypassNow += fast * ((v[Bypass] > 0.5f ? 1.f : 0.f) - bypassNow);

      const float in[2] = {left[i], right[i]};
      float x[2], e[2] = {0, 0};
      for (int ch = 0; ch < 2; ++ch) {
        pre[ch].push(in[ch]);
        x[ch] = pre[ch].read(1.f + preNow);
        er[ch].push(x[ch]);
        for (int t = 0; t < taps; ++t) {
          tapNow[ch][t] += slow * (tapTarget[ch][t] - tapNow[ch][t]);
          e[ch] += er[ch].read(tapNow[ch][t]) * tapGain[t] * ((t + ch) % 3 == 2 ? -1.f : 1.f);
        }
        for (int a = 0; a < 4; ++a) {          // difusores all-pass
          const float d = ap[ch][a].at(apLen[ch][a] - 1), y = x[ch] + apGain * d;
          ap[ch][a].push(y);
          x[ch] = d - apGain * y;
        }
      }

      float o[8];
      for (int l = 0; l < 8; ++l) {
        lenNow[l] += slow * (lenTarget[l] - lenNow[l]);
        const float mod = modDepth * (float) lfo[l];
        o[l] = fdn[l].read(std::max(2.f, lenNow[l] + mod) - 1.f);
      }
      const float late[2] = {0.5f * (o[0] - o[2] + o[4] - o[6]), 0.5f * (o[1] - o[3] + o[5] - o[7])};
      for (int l = 0; l < 8; ++l) { lp[l] = o[l] + damp * (lp[l] - o[l]); o[l] = lp[l] * gain[l]; }
      for (int h = 1; h < 8; h <<= 1)          // matriz Hadamard (realimentación sin pérdidas)
        for (int a = 0; a < 8; a += h * 2)
          for (int b = a; b < a + h; ++b) { const float p = o[b], q = o[b + h]; o[b] = p + q; o[b + h] = p - q; }
      for (int l = 0; l < 8; ++l) fdn[l].push(o[l] * 0.35355339f + 0.5f * x[l & 1]);

      float w[2];
      for (int ch = 0; ch < 2; ++ch) {
        double y = late[ch] * k.lateGain + e[ch] * earlyNow * k.earlyGain;
        for (int f = 0; f < 5; ++f) {
          const Coeffs& c = co[f]; double* st = z[ch][f];
          const double out = c.b0 * y + st[0];
          st[0] = c.b1 * y - c.a1 * out + st[1];
          st[1] = c.b2 * y - c.a2 * out;
          y = out;
        }
        w[ch] = (float) y;
      }
      const float mid = 0.5f * (w[0] + w[1]), side = 0.5f * (w[0] - w[1]) * widthNow;
      const float dryG = std::cos(mixNow * (float) pi * 0.5f), wetG = std::sin(mixNow * (float) pi * 0.5f) * levelNow * duck;
      const float out[2] = {clip(in[0] * dryG + (mid + side) * wetG), clip(in[1] * dryG + (mid - side) * wetG)};
      left[i]  = out[0] + bypassNow * (in[0] - out[0]);
      if (right != left) right[i] = out[1] + bypassNow * (in[1] - out[1]);
    }
  }

private:
  struct Character { float length, earlyScale, earlyGain, lateGain, dampBias, mod; };
  //                               tamaño  ER(t)  ER(g)  cola  damping  mod
  const Character chars[8] = {{0.80f, 0.8f, 0.90f, 0.55f, 0.00f, 1.0f},   // Drum Room
                              {1.35f, 1.5f, 0.60f, 0.55f, 0.00f, 1.0f},   // Drum Hall
                              {0.70f, 0.3f, 0.35f, 0.65f,-0.18f, 1.2f},   // Percussion Plate
                              {1.50f, 1.7f, 0.55f, 0.55f, 0.02f, 1.1f},   // Percussion Hall
                              {0.45f, 0.5f, 1.10f, 0.55f, 0.05f, 0.5f},   // Short Reverb
                              {1.75f, 1.9f, 0.45f, 0.50f,-0.03f, 1.3f},   // Long Reverb
                              {1.60f, 2.2f, 0.30f, 0.50f,-0.10f, 2.0f},   // Ambient Perc
                              {0.65f, 0.7f, 1.00f, 0.60f, 0.22f, 1.8f}};  // Vintage Room
  static constexpr int taps = 8, block = 32;
  double fs = 44100;
  Delay pre[2], er[2], fdn[8], ap[2][4];
  Coeffs co[5];
  double z[2][5][2] = {}, phase = 0, lfo[8] = {};
  float s[NumParams] = {}, lp[8] = {}, gain[8] = {}, lenNow[8] = {}, lenTarget[8] = {}, tapNow[2][8] = {}, tapTarget[2][8] = {}, tapGain[8] = {};
  float preNow = 0, preTarget = 0, damp = 0, apGain = 0, modDepth = 0, duck = 1;
  float mixNow = 0, levelNow = 1, widthNow = 1, earlyNow = 0, bypassNow = 0;
  int apLen[2][4] = {}, type = 0, ctl = 0; bool first = true;

  int samples(double ms) const { return (int) (ms * 0.001 * fs) + 1; }
  float coef(double seconds) const { return (float) (1.0 - std::exp(-1.0 / (seconds * fs))); }
  static float clip(float x) {                 // protección suave por encima de -0.45 dBFS
    const float a = std::abs(x);
    return a <= 0.95f ? x : std::copysign(0.95f + 0.05f * std::tanh((a - 0.95f) / 0.05f), x);
  }
  void update(const float* v) {
    const float k1 = (float) (1.0 - std::exp(-(double) block / (0.03 * fs)));
    for (int i = 0; i < NumParams; ++i) s[i] += k1 * (v[i] - s[i]);
    const Character& k = chars[type];
    const float scale = (0.35f + 0.9f * v[Size] / 100.f);
    static const float base[8] = {29.7f, 37.1f, 41.1f, 43.7f, 53.3f, 59.9f, 67.7f, 73.1f};
    for (int l = 0; l < 8; ++l) {
      lenTarget[l] = (float) (base[l] * k.length * scale * 0.001 * fs);
      // ganancia por línea para que la cola caiga 60 dB en "Decay" segundos
      gain[l] = (float) std::pow(10.0, -3.0 * (first ? lenTarget[l] : lenNow[l]) / (std::max(0.1f, s[Decay]) * fs));
      lfo[l] = std::sin(phase + l * pi / 4);
    }
    static const float tl[8] = {4.3f, 7.9f, 11.6f, 16.4f, 21.1f, 27.5f, 33.8f, 41.2f};
    static const float tr[8] = {5.1f, 8.8f, 12.9f, 15.2f, 23.0f, 26.1f, 35.9f, 39.4f};
    for (int t = 0; t < taps; ++t) {
      tapTarget[0][t] = std::max(2.f, (float) (tl[t] * k.earlyScale * scale * 0.001 * fs));
      tapTarget[1][t] = std::max(2.f, (float) (tr[t] * k.earlyScale * scale * 0.001 * fs));
      tapGain[t] = 0.5f * std::pow(0.82f, (float) t);
    }
    static const float al[2][4] = {{4.7f, 3.6f, 12.7f, 9.3f}, {5.1f, 3.9f, 11.9f, 8.7f}};
    for (int c = 0; c < 2; ++c) for (int a = 0; a < 4; ++a) apLen[c][a] = samples(al[c][a]);
    apGain = 0.75f * s[Diffusion] / 100.f;
    const double fc = 20000.0 * std::pow(0.05, std::clamp(s[Damping] / 100.f + k.dampBias, 0.f, 1.f));
    damp = (float) std::exp(-2 * pi * std::min(fc, fs * 0.47) / fs);
    modDepth = (float) (s[Depth] / 100.f * k.mod * 0.0004 * fs);
    phase = std::fmod(phase + 2 * pi * s[Rate] * block / fs, 2 * pi);
    preTarget = (float) (v[PreDelay] * 0.001 * fs);
    eqCoeffs(s, fs, co);
    if (first) {
      std::copy(lenTarget, lenTarget + 8, lenNow);
      for (int c = 0; c < 2; ++c) std::copy(tapTarget[c], tapTarget[c] + taps, tapNow[c]);
      preNow = preTarget; mixNow = v[Mix] / 100.f; levelNow = std::pow(10.f, v[Level] / 20.f);
      widthNow = v[Width] / 100.f; earlyNow = v[Early] / 100.f; bypassNow = v[Bypass]; first = false;
    }
  }
};
}
