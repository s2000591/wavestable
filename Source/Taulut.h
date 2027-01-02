#pragma once
// Taulut.h — aaltotaulut (ei JUCEa). 16 taulua × 16 kehystä, kaistarajattu oktaaveittain.
// Kuusi ensimmäistä tulee kirjaston Aaltopankista, loput lasketaan tässä yläsävelistä. Uudet lisätään aina loppuun:
// järjestysnumero on pysyvä, koska automaatio viittaa siihen.
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>
#include "Aaltotaulu.h"

namespace ws
{
constexpr double kPi = 3.14159265358979323846;
class Taulut
{
public:
    static constexpr int kTauluja = 16, kKehyksia = 16, kTasoja = 10, kYla = 512;
    static const Taulut& get() { static const Taulut t; return t; }
    static const char* nimi (int i)
    {
        static const char* n[kTauluja] = { "Analoginen", "Kurkku", "Lasi", "Digi", "Urku", "Myrkky", "Synkka", "Taitto",
                                           "Pulssi", "Metalli", "Bitti", "Pyyhkäisy", "Usva", "Muuntaja", "Arpa", "Rinki" };
        return n[std::clamp (i, 0, kTauluja - 1)];
    }
    static constexpr int koko (int taso) { const int k = 2048 >> taso; return k < 256 ? 256 : k; }      // korkeilla nuoteilla riittää lyhyt
    const float* data (int taulu, int taso) const { return &d[(size_t) taulu * laatta + alku[(size_t) taso]]; }        // kehykset peräkkäin, askel koko + 1
    // Ylin yläsävel saa taittua hieman (yli 14 kHz): muuten nuotti tummuisi kuuluvasti joka oktaavin lopussa
    static int tasoille (double inc) { int t = 0; for (double h = kYla; t < kTasoja - 1 && h * inc > 0.68; h *= 0.5) ++t; return t; }
    float arvo (int taulu, double kehys01, double vaihe) const      // käyttöliittymän piirtoon
    {
        const double p = std::clamp (kehys01, 0.0, 1.0) * (kKehyksia - 1); const int f = std::min (kKehyksia - 2, (int) p); const float m = (float) (p - f);
        const int n = koko (2); const float* a = data (taulu, 2) + f * (n + 1); const double x = (vaihe - std::floor (vaihe)) * n; const int i = (int) x; const float u = (float) (x - i);
        const float ya = a[i] + u * (a[i + 1] - a[i]), yb = a[n + 1 + i] + u * (a[n + 2 + i] - a[n + 1 + i]); return ya + m * (yb - ya);
    }

private:
    using C = std::complex<double>; using S = std::vector<C>;
    std::vector<float> d; std::array<size_t, kTasoja> alku {}; size_t laatta = 0;
    static void fft (S& a, bool inv)
    {
        const size_t n = a.size();
        for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap (a[i], a[j]); }
        for (size_t len = 2; len <= n; len <<= 1)
        {
            const C w = std::polar (1.0, (inv ? 2.0 : -2.0) * kPi / (double) len);
            for (size_t i = 0; i < n; i += len) { C k = 1.0; for (size_t j = 0; j < len / 2; ++j, k *= w) { const C u = a[i + j], v = a[i + j + len / 2] * k; a[i + j] = u + v; a[i + j + len / 2] = u - v; } }
        }
    }
    template <class F> static S aallosta (F f) { constexpr int n = 2048; S s ((size_t) n); for (int i = 0; i < n; ++i) s[(size_t) i] = f (i / (double) n); fft (s, false); for (auto& v : s) v /= (double) n; return s; }
    static double satu (uint32_t a) { a ^= a >> 16; a *= 0x7feb352du; a ^= a >> 15; a *= 0x846ca68bu; a ^= a >> 16; return a / 4294967296.0; }
    static S spektri (int b, double x)
    {
        const C sini (0, -1); S s ((size_t) kYla + 1); auto rivi = [&] (auto g) { for (int h = 1; h <= kYla; ++h) s[(size_t) h] = sini * (double) g (h); return s; };
        switch (b)
        {
            case 6:  { const double r = 1 + 3.5 * x; return aallosta ([r] (double t) { const double u = t * r, e = t > 0.96 ? (1 - t) / 0.04 : 1.0; return (1 - 2 * (u - std::floor (u))) * e; }); }              // synkattu saha
            case 7:  { const double g = 0.9 + 6.5 * x * x + 1.5 * x; return aallosta ([g, x] (double t) { return std::sin (g * (std::sin (2 * kPi * t) + 0.18 * x)); }); }      // siniaallon taitto
            case 8:  { const double w = 0.5 - 0.46 * std::pow (x, 0.7); return rivi ([w] (int h) { return std::sin (kPi * h * w) / h; }); }                                       // pulssi 50 % -> 4 %
            case 9:  { for (int k = 0; k < 26; ++k) { const int h = k == 0 ? 1 : 1 + (int) std::lround (std::pow (k, 1.33) * 1.7 + 2.2 * satu ((uint32_t) k + 41)); const double c = 3 + 20 * x; s[(size_t) h] += std::polar (std::exp (-0.5 * std::pow ((k - c) / 3.6, 2)) * 0.8 + (k == 0 ? 1.0 - 0.45 * x : 0.10 / (1 + k * 0.3)), -kPi / 2 + 5.1 * k * k); } return s; }
            case 10: { const double q = std::pow (2.0, 4.0 - 3.3 * x), n = std::round (128 * std::pow (2.0, -4.0 * x)); return aallosta ([q, n] (double t) { const double u = std::floor (t * n) / n; return std::round ((1 - 2 * u) * q) / q; }); }
            case 11: { const double c = 1.5 * std::pow (36.0, x); return rivi ([c] (int h) { const double l = std::log2 (h / c); return (1.0 / h) * (1.0 / std::sqrt (1 + std::pow (h / c, 5))) + 1.1 * std::exp (-l * l * 14) / std::sqrt (c) / std::sqrt ((double) h); }); }
            case 12: { for (int h = 1; h <= kYla; ++h) s[(size_t) h] = std::polar (std::pow (h, -1.05 - 0.5 * (1 - x)) * (0.35 + 0.65 * satu ((uint32_t) h * 31u)), -kPi / 2 + (h > 1 ? x * 2 * kPi * satu ((uint32_t) h * 97u + 5) : 0)); return s; }      // vaiheet hajoavat: terä katoaa
            case 13: { const double g = 1 + 9 * x; return aallosta ([g, x] (double t) { const double a = std::sin (2 * kPi * t), h = std::tanh (g * (a + 0.35 * x * std::sin (6 * kPi * t))); return h - 0.55 * x * std::abs (a) + 0.25 * x * std::tanh (12 * std::sin (2 * kPi * (t * 4 + 0.07))) * std::abs (a); }); }      // kyllästyvä rautasydän
            case 14: { const double p = x * 5; const int a = std::min (4, (int) p); const double m = 0.5 - 0.5 * std::cos (kPi * (p - a)); for (int h = 1; h <= 64; ++h) { auto g = [h] (int k) { const double r = satu ((uint32_t) (k * 1000 + h)); return h == 1 ? 0.8 : std::pow (r, 3.5) * 1.5 * std::pow (h, -0.55); }; s[(size_t) h] = sini * ((1 - m) * g (a) + m * g (a + 1)) * (satu ((uint32_t) h * 7 + 3) > 0.5 || h == 1 ? 1.0 : -1.0); } return s; }
            default: { const double k = 1 + 14 * x; return aallosta ([k, x] (double t) { const double v = 0.5 - 0.5 * std::cos (2 * kPi * t); return std::sin (2 * kPi * t) * (1 - 0.7 * x) + v * std::sin (2 * kPi * t * k); }); }      // ikkunoitu kantoaalto
        }
    }
    Taulut()
    {
        for (int t = 0; t < kTasoja; ++t) { alku[(size_t) t] = laatta; laatta += (size_t) ((koko (t) + 1) * kKehyksia); } d.assign (laatta * kTauluja, 0.0f); const auto& kirja = kfx::Aaltopankki::get();
        for (int b = 0; b < kTauluja; ++b) for (int f = 0; f < kKehyksia; ++f)
        {
            const double x = f / (double) (kKehyksia - 1); S s;
            if (b < kfx::Aaltopankki::kPankit) { const double p = x * (kfx::Aaltopankki::kKehykset - 1); const int a = std::min (kfx::Aaltopankki::kKehykset - 2, (int) p); const float *u = kirja.table (b, a, 0), *v = kirja.table (b, a + 1, 0); const double m = p - a; s = aallosta ([&] (double t) { const int i = (int) std::lround (t * 2048); return u[i] + m * (v[i] - u[i]); }); }
            else s = spektri (b, x);
            double e = 0; for (int h = 1; h <= kYla; ++h) e += 2 * std::norm (s[(size_t) h]); const double g = 0.3 / std::sqrt (std::max (1e-12, e));
            for (int t = 0; t < kTasoja; ++t)
            {
                const int n = koko (t), yla = kYla >> t; S q ((size_t) n);
                for (int h = 1; h <= yla; ++h) { const double r = h > yla * 3 / 4 && yla > 4 ? 0.5 + 0.5 * std::cos (kPi * (h - yla * 0.75) / (yla * 0.25 + 1)) : 1.0; q[(size_t) h] = s[(size_t) h] * g * r; q[(size_t) (n - h)] = std::conj (q[(size_t) h]); }
                fft (q, true); float* o = &d[(size_t) b * laatta + alku[(size_t) t] + (size_t) (f * (n + 1))]; for (int i = 0; i < n; ++i) o[i] = (float) q[(size_t) i].real(); o[n] = o[0];
            }
        }
    }
};
} // namespace ws
