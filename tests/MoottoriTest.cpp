// Moottorin testit ja demot ilman JUCEa:  MoottoriTest [kansio]   |   MoottoriTest tasot
#include <chrono>
#include <cstdio>
#include <cstring>
#include "Presetit.h"
using namespace ws; using V = std::vector<float>;
static int virheita = 0; static void check (bool ok, const std::string& w) { std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w.c_str()); if (! ok) ++virheita; }
struct N { double iskulla, pituus; int n; double v; };
static void soita (const Soundi& s, const std::vector<N>& nuotit, double iskuja, double bpm, V& L, V& R, int lohko = 256, double fs = 48000)
{
    auto m = std::make_unique<Moottori>(); const auto t = kfx::EfektiTila::lue (s.fx); m->set (s.a); m->prepare (fs); m->fx.rakenna (t); m->fx.prepare (fs); m->fx.aseta (t); const double sp = 60 / bpm * fs; const int n = (int) (iskuja * sp); L.assign ((size_t) n, 0); R = L;
    struct T { int t; bool on; int n; double v; }; std::vector<T> q; for (auto& x : nuotit) { q.push_back ({ (int) (x.iskulla * sp), true, x.n, x.v }); q.push_back ({ (int) ((x.iskulla + x.pituus) * sp), false, x.n, 0 }); } std::stable_sort (q.begin(), q.end(), [] (auto& a, auto& b) { return a.t != b.t ? a.t < b.t : a.on < b.on; });
    int p = 0; auto aja = [&] (int e) { while (p < e) { const int k = std::min (lohko, e - p); m->process (L.data() + p, R.data() + p, k, bpm, true, p / sp); p += k; } }; for (auto& x : q) { aja (std::min (n, x.t)); if (x.on) m->noteOn (x.n, x.v); else m->noteOff (x.n); } aja (n);
}
static void wav (const std::string& f, const V& L, const V& R) { FILE* o = std::fopen (f.c_str(), "wb"); if (! o) return; const uint32_t n = (uint32_t) L.size() * 4, h[] = { 0x46464952, n + 36, 0x45564157, 0x20746d66, 16, 0x00020001, 48000, 192000, 0x00100004, 0x61746164, n }; std::fwrite (h, 4, 11, o); for (size_t i = 0; i < L.size(); ++i) { const int16_t s[2] = { (int16_t) std::lround (32000 * L[i]), (int16_t) std::lround (32000 * R[i]) }; std::fwrite (s, 2, 2, o); } std::fclose (o); }
static double huippu (const V& x) { double p = 0; for (float v : x) p = std::max (p, (double) std::abs (v)); return p; }
static double rms (const V& x, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b; ++i) e += x[i] * x[i]; return std::sqrt (e / (double) (b - a)); }
static double taajuus (const V& x, double f0, size_t a, double fs = 48000)      // kapean kaistan vaiheen etenemä
{
    const size_t W = (size_t) (16 * fs / f0), H = (size_t) (.25 * fs / f0); auto vaihe = [&] (size_t s) { double c = 0, q = 0; for (size_t i = 0; i < W; ++i) { const double w = .5 - .5 * std::cos (2 * kPi * (double) i / (double) W), p = 2 * kPi * f0 * (double) (s + i) / fs; c += w * x[s + i] * std::cos (p); q -= w * x[s + i] * std::sin (p); } return std::atan2 (q, c); };
    double sum = 0, ed = vaihe (a); for (int i = 1; i <= 24; ++i) { const double v = vaihe (a + H * (size_t) i); sum += std::remainder (v - ed, 2 * kPi); ed = v; } return f0 + sum / (2 * kPi) * fs / (double) (H * 24);
}
static double hyppy (const V& x, size_t a, size_t b) { double p = 0; for (size_t i = a + 2; i < b; ++i) p = std::max (p, std::abs ((double) x[i] - 2 * x[i - 1] + x[i - 2])); return p; }      // naksahdus = suuri toinen erotus

int main (int argc, char** argv)
{
    if (argc > 1 && ! std::strcmp (argv[1], "tasot")) { for (int i = 0; i < (int) presetit().size(); ++i) std::printf ("        %.1f,\n", tasausDb (preset (i), presetit()[(size_t) i].ryhma == rBasso)); return 0; }
    const std::string d = argc > 1 ? argv[1] : "."; V L, R, A, B; Soundi p; p.a.v[pEpa] = 0; p.a.v[pLeveys] = 0; p.a.suodin = 0; p.a.v[pS] = 1; p.a.v[pA] = 0;
    double ero = 0; for (int t = 0; t < Taulut::kTauluja; ++t) for (int n : { 29, 57, 88 }) { auto q = p; q.a.kulma = { t, t, t, t }; q.a.v[pSyvyys] = 0; soita (q, { { 0, 6, n, .8 } }, 6, 120, L, R); const double f = 440 * std::pow (2.0, (n - 69) / 12.0); ero = std::max (ero, std::abs (1200 * std::log2 (taajuus (L, f, 24000) / f))); }
    check (ero < 1, "vire: suurin ero " + std::to_string (ero) + " senttiä");
    { double e = 0; for (size_t i = 0; i < L.size(); ++i) e = std::max (e, (double) std::abs (L[i] - R[i])); check (e < 1e-6, "leveys 0 = mono"); }
    { bool ok = true; for (int k = 0; k < 4; ++k) { auto q = p; q.a.kulma = { 0, 7, 9, 10 }; q.a.v[pX] = k == 0 || k == 3 ? -1 : 1; q.a.v[pY] = k < 2 ? -1 : 1; soita (q, { { 0, 2, 57, .8 } }, 2, 120, L, R); q.a.kulma.fill (q.a.kulma[(size_t) k]); q.a.v[pX] = q.a.v[pY] = (q.a.v[pX]); soita (q, { { 0, 2, 57, .8 } }, 2, 120, A, B); for (size_t i = 0; i < L.size(); ++i) ok = ok && std::abs (L[i] - A[i]) < 1e-5; } check (ok, "kulmassa soi vain oma taulu"); }
    { auto q = p; q.a.v[pEpa] = .6; q.a.v[pLeveys] = .5; q.a.suodin = 3; q.a.kulku = kKierto; q.a.reitti = valmis (1); const std::vector<N> n { { 0, 2, 50, .8 }, { .37, 2, 57, .7 }, { 1, 1, 62, 1 } }; soita (q, n, 4, 120, L, R); soita (q, n, 4, 120, A, B); check (L == A && R == B, "sama kappale soi joka kerta samalla tavalla"); soita (q, n, 4, 120, A, B, 37); double e = 0; for (size_t i = 0; i < L.size(); ++i) e = std::max (e, (double) std::abs (L[i] - A[i])); check (e < .02, "lohkon koko ei vaikuta: " + std::to_string (e)); }
    { Reitti r = valmis (4), q; nollaa (r); check (lueReitti (tekstina (r), q), "reitti luetaan tekstistä"); float e = 0; for (size_t i = 0; i < r.size(); ++i) e = std::max (e, std::abs (r[i].x - q[i].x) + std::abs (r[i].y - q[i].y)); check (e < .0021f && ! lueReitti ("1,2 roskaa", q), "reitti tallentuu tarkasti, roska hylätään"); }
    { auto q = p; q.a.kulma = { 0, 2, 7, 8 }; q.a.v[pX] = -.8; q.a.v[pLeveys] = .3; soita (q, { { 0, 8, 45, .8 } }, 8, 120, L, R); const double rauha = hyppy (L, 30000, 190000); q.a.kulku = kKierto; q.a.reitti = valmis (6); nollaa (q.a.reitti); q.a.v[pRNopeus] = J (3); soita (q, { { 0, 8, 45, .8 } }, 8, 120, A, B); const double liike = hyppy (A, 30000, 190000); check (liike < 2.2 * rauha + .05, "nopea hyppelykään ei naksu: " + std::to_string (rauha) + " -> " + std::to_string (liike)); }
    { auto q = p; q.a.kulma = { 4, 4, 4, 4 }; q.a.v[pSyvyys] = 0; std::vector<N> n; for (int i = 0; i < 32; ++i) n.push_back ({ i * .25, 3, 40 + (i * 7) % 30, .9 }); soita (q, n, 10, 120, L, R); check (hyppy (L, 0, L.size()) < .12, "äänien ryöstö ei naksu: " + std::to_string (hyppy (L, 0, L.size()))); }
    double lo = 99, hi = -99; for (int i = 0; i < (int) presetit().size(); ++i)
    {
        const auto s = preset (i); const auto& q = presetit()[(size_t) i]; const double e = tasausDb (s, q.ryhma == rBasso) - s.a.v[pTaso]; lo = std::min (lo, e); hi = std::max (hi, e);
        soita (s, { { 0, 1, 48, 1 }, { 1, 1, 55, .8 }, { 2, 2, 60, .6 }, { 2, 2, 64, .9 }, { 2, 2, 67, .9 } }, 60, 120, L, R); const double h = std::max (huippu (L), huippu (R)); if (h > .9 || h < .08) check (false, std::string (q.nimi) + " huippu " + std::to_string (h)); if (const double r = rms (L, L.size() - 9600, L.size()); r > 2e-3) check (false, std::string (q.nimi) + " ei hiljene " + std::to_string (r));
    }
    check (hi - lo < 1.5, "presetit yhtä kovia: ero " + std::to_string (hi - lo) + " dB");
    { int huonot = 0; for (uint32_t s = 1; s <= 60; ++s) { const auto a = arvo ((int) (s % rCount), s * 7919); soita (a, { { 0, 6, 48, .8 } }, 8, 120, L, R); const double r = rms (L, 24000, 120000); if (huippu (L) > .95 || r < .004 || r > .3) ++huonot; } check (huonot <= 1, "arvonta: 60 soundia, huonoja " + std::to_string (huonot)); }

    // demot
    const int sointu[4][4] = { { 45, 57, 60, 64 }, { 41, 57, 60, 65 }, { 48, 55, 60, 64 }, { 43, 55, 59, 62 } }; auto demo = [&] (const char* nimi, const std::string& f) { for (int i = 0; i < (int) presetit().size(); ++i) if (! std::strcmp (presetit()[(size_t) i].nimi, nimi)) { std::vector<N> n; const int r = presetit()[(size_t) i].ryhma;
        if (r == rPadi || r == rRytmi || r == rOuto) { for (int t = 0; t < 4; ++t) for (int k : sointu[t]) n.push_back ({ t * 4.0, 3.9, k, .8 }); soita (preset (i), n, 20, 110, L, R); }
        else { static const int l[] = { 69, 72, 76, 74, 72, 71, 69, 64, 65, 69, 72, 71, 67, 71, 74, 76 }; for (int k = 0; k < 32; ++k) n.push_back ({ k * .5, r == rBasso ? .3 : .45, r == rBasso ? sointu[k / 8][0] - 12 + (k % 4 == 3 ? 12 : 0) : l[k % 16], k % 4 ? .7 : 1.0 }); soita (preset (i), n, 20, 124, L, R); } wav (d + "/" + f + ".wav", L, R); } };
    demo ("Yövuoro", "01-yovuoro"); demo ("Vektori -86", "02-vektori-86"); demo ("Hutera kello", "03-hutera-kello"); demo ("Goa-viilto", "04-goa-viilto"); demo ("Kulmasta kulmaan", "05-kulmasta-kulmaan"); demo ("Jousibasso", "06-jousibasso"); demo ("50 Hz", "07-50-hz"); demo ("Jousi poikki", "08-jousi-poikki");
    std::printf (virheita ? "%d VIRHETTÄ\n" : "Kaikki ok\n", virheita); return virheita != 0;
}
