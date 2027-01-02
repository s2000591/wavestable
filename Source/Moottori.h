#pragma once
// Moottori.h — Wavestablen moottori (ei JUCEa).
// Neljä aaltotaulua ruudun kulmissa, piste sekoittaa ne. Piste on jousen päässä: EPÄVAKAUS löysää jousta ja tönii sitä.
// Jokaisella nuotilla on oma pisteensä. Ääniketju: 4 taulua -> sub -> suodin -> voimakkuus -> efektit -> turva.
#include <atomic>
#include <cstdlib>
#include <string>
#include "Efektiketju.h"
#include "SafetyChain.h"
#include "Suotimet.h"
#include "Taulut.h"

namespace ws
{
enum P { pX = 0, pY, pSyvyys, pSyvLiike, pEpa, pKarheus, pLeveys, pSub, pRMaara, pRNopeus, pCut, pReso, pVerho, pMA, pMD, pA, pD, pS, pR, pTaso, pCount };
struct Maaritys { const char* id; const char* nimi; double lo, hi, def; };
inline const std::array<Maaritys, pCount>& maaritykset()
{
    static const std::array<Maaritys, pCount> m { {
        { "x", "Piste X", -1, 1, 0 }, { "y", "Piste Y", -1, 1, 0 }, { "syvyys", "Syvyys", 0, 1, .3 }, { "syvliike", "Syvyyden liike", -1, 1, 0 },
        { "epavakaus", "Epävakaus", 0, 1, .1 }, { "karheus", "Karheus", 0, 1, 0 }, { "leveys", "Leveys", 0, 1, .4 }, { "sub", "Sub", 0, 1, 0 },
        { "rmaara", "Reitin määrä", 0, 1, 1 }, { "rnopeus", "Reitin nopeus", 0, 1, .5 },
        { "cut", "Cutoff", 0, 1, .8 }, { "reso", "Resonanssi", 0, 1, .1 }, { "verho", "Verhon määrä", -1, 1, 0 }, { "mattack", "Liikeverhon attack", 0, 1, 0 }, { "mdecay", "Liikeverhon decay", 0, 1, .5 },
        { "attack", "Attack", 0, 1, .1 }, { "decay", "Decay", 0, 1, .5 }, { "sustain", "Sustain", 0, 1, .8 }, { "release", "Release", 0, 1, .4 }, { "taso", "Taso", -30, 18, 0 } } };
    return m;
}
constexpr int kSuotimet = 10;      // 0 = pois
inline int suodinTyyppi (int i) { using S = kh::Suodin; static const int t[kSuotimet] = { -1, S::tIr3109, S::tMoog, S::tSem, S::tWasp, S::tSteiner, S::tMs20Ota, S::tMrgLpfA, S::tMuovi24, S::tKuikka }; return t[std::clamp (i, 0, kSuotimet - 1)]; }
inline const char* suodinNimi (int i) { return i <= 0 ? "Pois" : kh::Suodin::name (suodinTyyppi (i)); }
inline double attackS (double v) { return 0.001 * std::pow (8000.0, v); }       // 1 ms .. 8 s
inline double decayS (double v) { return 0.02 * std::pow (600.0, v); }          // 20 ms .. 12 s
inline double releaseS (double v) { return 0.01 * std::pow (1200.0, v); }       // 10 ms .. 12 s
inline double cutoffHz (double v) { return 30.0 * std::pow (600.0, v); }        // 30 Hz .. 18 kHz

// Reitti: 64 pistettä tasaisin aikavälein, joten piirretyn viivan nopeusvaihtelu säilyy. Suhteessa alkupisteeseen.
struct Piste { float x = 0, y = 0; };
constexpr int kPisteita = 64;
using Reitti = std::array<Piste, kPisteita>;
enum Kulku { kPois = 0, kKerran, kKierto, kEdestakaisin, kKulkuja };
inline const char* kulkuNimi (int i) { static const char* n[] = { "Pois", "Kerran", "Kierto", "Edestakaisin" }; return n[std::clamp (i, 0, 3)]; }
constexpr int kJakoja = 10;
inline double jakoIskuina (double v) { static const double b[kJakoja] = { .25, .5, .75, 1, 2, 3, 4, 8, 16, 32 }; return b[std::clamp ((int) std::lround (v * (kJakoja - 1)), 0, kJakoja - 1)]; }
inline const char* jakoNimi (double v) { static const char* n[kJakoja] = { "1/16", "1/8", "1/8.", "1/4", "1/2", "1/2.", "1 t", "2 t", "4 t", "8 t" }; return n[std::clamp ((int) std::lround (v * (kJakoja - 1)), 0, kJakoja - 1)]; }
inline double kierrosS (double v) { return 0.08 * std::pow (400.0, v); }        // 80 ms .. 32 s
inline Piste kohta (const Reitti& r, double t, bool suljettu)
{
    const int n = suljettu ? kPisteita : kPisteita - 1; const double p = std::clamp (t, 0.0, 1.0) * n; const int i = std::min (n - 1, (int) p); const float f = (float) (p - i); const auto &a = r[(size_t) i], &b = r[(size_t) ((i + 1) % kPisteita)];
    return { a.x + f * (b.x - a.x), a.y + f * (b.y - a.y) };
}
constexpr int kValmiita = 8;
inline const char* valmisNimi (int i) { static const char* n[kValmiita] = { "Ympyrä", "Kahdeksikko", "Neliö", "Viiva", "Spiraali", "Siksak", "Hyppely", "Ruusu" }; return n[std::clamp (i, 0, kValmiita - 1)]; }
inline Reitti valmis (int i)       // absoluuttisina, alkupisteen kanssa; alku() siirtää nollaan
{
    Reitti r; static const Piste neli[4] = { { -.8f, -.8f }, { .8f, -.8f }, { .8f, .8f }, { -.8f, .8f } }, hypp[8] = { { -.8f, -.8f }, { .7f, .8f }, { .8f, -.7f }, { -.2f, .1f }, { -.8f, .7f }, { .3f, -.8f }, { .8f, .2f }, { -.7f, -.1f } };
    for (int k = 0; k < kPisteita; ++k)
    {
        const double t = k / (double) kPisteita, a = 2 * kPi * t; double x = 0, y = 0;
        if (i == 0) { x = -.8 * std::cos (a); y = -.8 * std::sin (a); } else if (i == 1) { x = .85 * std::sin (a); y = .75 * std::sin (2 * a); }
        else if (i == 2) { const double p = t * 4; const int s = (int) p; const auto &u = neli[s], &v = neli[(s + 1) % 4]; x = u.x + (p - s) * (v.x - u.x); y = u.y + (p - s) * (v.y - u.y); }
        else if (i == 3) { const double p = k / (double) (kPisteita - 1); x = -.85 + 1.7 * p; y = -.85 + 1.7 * p; } else if (i == 4) { const double q = .9 * k / (double) (kPisteita - 1); x = q * std::cos (3 * a); y = q * std::sin (3 * a); }
        else if (i == 5) { const double p = k / (double) (kPisteita - 1); x = -.85 + 1.7 * p; const double z = p * 3; y = .8 * (2 * std::abs (2 * (z - std::floor (z + .5))) - 1); } else if (i == 6) { const auto& h = hypp[(k / 8) % 8]; x = h.x; y = h.y; }
        else { const double q = .85 * std::cos (2 * a); x = q * std::cos (a); y = q * std::sin (a); }
        r[(size_t) k] = { (float) x, (float) y };
    }
    return r;
}
inline Piste nollaa (Reitti& r) { const auto a = r[0]; for (auto& p : r) { p.x -= a.x; p.y -= a.y; } return a; }
inline std::string tekstina (const Reitti& r) { std::string o; for (auto& p : r) o += (o.empty() ? "" : " ") + std::to_string ((int) std::lround (p.x * 1000)) + "," + std::to_string ((int) std::lround (p.y * 1000)); return o; }
inline bool lueReitti (const std::string& t, Reitti& r)
{
    Reitti q; const char* s = t.c_str(); for (auto& p : q) { char* e = nullptr; const long x = std::strtol (s, &e, 10); if (e == s || *e != ',') return false; s = e + 1; const long y = std::strtol (s, &e, 10); if (e == s) return false; s = e; p = { (float) std::clamp (x * .001, -2.0, 2.0), (float) std::clamp (y * .001, -2.0, 2.0) }; }
    r = q; return true;
}

struct Asetus
{
    std::array<int, 4> kulma { 0, 1, 2, 3 };      // A vasen ylä, B oikea ylä, C oikea ala, D vasen ala
    int kulku = kPois, suodin = 1; bool tahti = true; std::array<double, pCount> v {}; Reitti reitti {};
    Asetus() { for (size_t i = 0; i < v.size(); ++i) v[i] = maaritykset()[i].def; }
};
// Kulmien osuudet pisteessä (y alaspäin). Keskellä korjataan puolet tasohäviöstä.
inline std::array<double, 4> osuudet (double x, double y)
{
    const double u = .5 + .5 * std::clamp (x, -1.0, 1.0), w = .5 + .5 * std::clamp (y, -1.0, 1.0); std::array<double, 4> q { (1 - u) * (1 - w), u * (1 - w), u * w, (1 - u) * w };
    double e = 0; for (double a : q) e += a * a; const double g = std::pow (e, -.25); for (double& a : q) a *= g; return q;
}
struct Kohina { uint32_t s = 1; double operator() () { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (int32_t) s * (1.0 / 2147483648.0); } };

struct Nakyma { struct Pallo { std::atomic<float> x { 0 }, y { 0 }, voima { 0 }; }; std::array<Pallo, 8> pallo; };

class Aani
{
public:
    enum Vaihe { kVapaa = 0, kNousu, kLasku, kLoppu };
    int nuotti = -1; bool pohjassa = false; uint32_t ika = 0; Vaihe vaihe = kVapaa;
    void prepare (double rate, int nro) { fs = rate; for (int c = 0; c < 2; ++c) suodin[c].prepare (fs, 77 + (uint32_t) (nro * 2 + c)); vaihe = kVapaa; jono = -1; tyyppi = -2; }
    bool soi() const { return vaihe != kVapaa; }
    double voima() const { return soi() ? env : 0; }
    void aloita (const Asetus& a, int n, double v, uint32_t siemen)
    {
        nuotti = n; pohjassa = true; if (soi() && env > 1e-3) { jono = n; jonoV = v; jonoS = siemen; return; } kayntiin (a, n, v, siemen);
    }
    void irti() { pohjassa = false; if (soi()) { if (jono >= 0) jonoIrti = true; else vaihe = kLoppu; } }

    void process (const Asetus& a, float* L, float* R, int n, double bend, double pyora, double bpm)
    {
        int i = 0;
        while (i < n && soi())
        {
            if (lask <= 0) { ohjaus (a, bend, pyora, bpm); lask = kOhj; }
            const int m = std::min (n - i, lask); lask -= m; for (int k = 0; k < m; ++k, ++i) if (! nayte (a, L[i], R[i])) break;
        }
    }
    double px = 0, py = 0;

private:
    static constexpr int kOhj = 16, kOsk = 4;
    void kayntiin (const Asetus& a, int n, double v, uint32_t siemen)
    {
        nuotti = n; vaihe = kNousu; env = 0; menv = 0; mnousu = true; vel = v; rt = 0; lask = 0; eka = true; rng.s = siemen | 1u; hz0 = 440 * std::pow (2.0, (n - 69) / 12.0);
        const double e = a.v[pEpa]; px = a.v[pX]; py = a.v[pY]; const double w0 = jousi (e); vx = 1.2 * e * e * w0 * rng(); vy = 1.2 * e * e * w0 * rng();
        static const double alut[kOsk] = { 0, 0, .31, .67 }; const double l = a.v[pLeveys]; for (int k = 0; k < kOsk; ++k) ph[k] = k < 2 ? 0 : alut[k] * std::min (1.0, l * 8); subPh = 0; for (auto& q : koh) q = 0; for (auto& s : suodin) if (tyyppi >= 0) s.reset(); jonoIrti = false; jono = -1;
    }
    static double jousi (double e) { return 2 * kPi * 25 * std::pow (10.0, -e); }
    void ohjaus (const Asetus& a, double bend, double pyora, double bpm)
    {
        const auto& s = a.v; const double dt = kOhj / fs, e = s[pEpa]; kentat = &Taulut::get();
        // reitti
        double tx = s[pX], ty = s[pY];
        if (a.kulku != kPois)
        {
            double t = a.kulku == kKerran ? std::min (1.0, rt) : rt - std::floor (rt); if (a.kulku == kEdestakaisin) { const double q = rt * .5 - std::floor (rt * .5); t = q < .5 ? 2 * q : 2 - 2 * q; }
            const auto p = kohta (a.reitti, t, a.kulku == kKierto); tx += s[pRMaara] * p.x; ty += s[pRMaara] * p.y; rt += a.tahti ? dt * std::max (20.0, bpm) / 60 / jakoIskuina (s[pRNopeus]) : dt / kierrosS (s[pRNopeus]);
        }
        // jousi: tiukka ja vaimennettu -> löysä ja heiluva
        const double w0 = jousi (e), z = 1 - .9 * std::pow (e, .6); for (int k = 0; k < 5; ++k) { const double c = 1 - std::exp (-2 * kPi * (k < 2 ? 1.3 : .45) * dt); koh[k] += (rng() * std::sqrt (3 * (2 - c) / c) - koh[k]) * c; }
        tx = std::clamp (tx, -1.0, 1.0) + .45 * e * e * koh[0]; ty = std::clamp (ty, -1.0, 1.0) + .45 * e * e * koh[1];
        vx += dt * (w0 * w0 * (tx - px) - 2 * z * w0 * vx); vy += dt * (w0 * w0 * (ty - py) - 2 * z * w0 * vy); px += dt * vx; py += dt * vy;
        if (std::abs (px) > 1) { px = std::copysign (1.0, px); vx *= -.5; } if (std::abs (py) > 1) { py = std::copysign (1.0, py); vy *= -.5; }      // kimpoaa reunasta
        // liikeverho
        if (mnousu) { menv += dt / attackS (s[pMA]); if (menv >= 1) { menv = 1; mnousu = false; } } else menv *= std::exp (-5 * dt / decayS (s[pMD]));
        const double syv = s[pSyvyys] + s[pSyvLiike] * menv + .6 * pyora + .12 * e * koh[2], lev = s[pLeveys], ka = s[pKarheus];
        const double sentit = e * (9 * (px - tx) + 5 * e * koh[3]), hz = hz0 * bend * std::exp2 (sentit / 1200); static const double er[kOsk] = { -1, 1, .41, -.37 }; n_osk = lev < .005 ? 2 : 4;
        for (int k = 0; k < kOsk; ++k) inc[k] = std::min (.45, hz * std::exp2 (er[k] * 16 * lev * lev / 1200) / fs); subInc = .5 * hz / fs;
        taso = Taulut::tasoille (inc[1]); if (ka > .002) taso = std::max (0, taso - (int) std::lround (3 * ka)); koko = Taulut::koko (taso); for (int k = 0; k < 4; ++k) taulu[k] = kentat->data (a.kulma[(size_t) k], taso);
        for (int c = 0; c < 2; ++c)
        {
            const double si = (c ? 1 : -1) * .3 * e * koh[4]; const auto o = osuudet (px + si, py - si); for (size_t k = 0; k < 4; ++k) { if (eka) w[c][k] = o[k]; dw[c][k] = (o[k] - w[c][k]) / kOhj; }
            const double f = std::clamp (syv + .15 * si, 0.0, 1.0) * (Taulut::kKehyksia - 1.001); if (eka) keh[c] = f; dkeh[c] = (f - keh[c]) / kOhj;
        }
        karhu = std::min (1.0, ka * 6); portaat = std::round (160 * std::exp2 (-3.6 * ka)); bitit = std::exp2 (8 - 5.5 * ka); const double c = eka ? 1 : 1 - std::exp (-dt / .01); subG += (s[pSub] - subG) * c; levG += (.75 * std::min (1.0, lev * 1.5) - levG) * c;
        // voimakkuusverho
        aK = 1 - std::exp (-1.6094 / (attackS (s[pA]) * fs)); dK = std::exp (-5 / (decayS (s[pD]) * fs)); rK = std::exp (-6.9 / (releaseS (s[pR]) * fs)); sus = s[pS];
        const int ty2 = suodinTyyppi (a.suodin); if (ty2 != tyyppi) { tyyppi = ty2; if (tyyppi >= 0) for (auto& q : suodin) { q.setType (tyyppi); q.reset(); } }
        if (tyyppi >= 0) { const double cut = std::clamp (cutoffHz (s[pCut]) * std::pow (hz0 * bend / 261.6, .4) * std::exp2 (6 * s[pVerho] * menv * (.5 + .5 * vel)), 25.0, std::min (18000.0, .42 * fs)); for (auto& q : suodin) q.set (cut, s[pReso], .15, tyyppi == kh::Suodin::tKuikka ? .3 : 0, .2); }
        eka = false;
    }
    double osk (int c, double p) const
    {
        const int f = (int) keh[c]; const double m = keh[c] - f; const size_t ask = (size_t) (koko + 1); double y = 0; const double x = p * koko; const int i = (int) x; const double u = x - i;
        for (int k = 0; k < 4; ++k) { const float* a = taulu[k] + (size_t) f * ask; const float* b = a + ask; const double ya = a[i] + u * (a[i + 1] - a[i]), yb = b[i] + u * (b[i + 1] - b[i]); y += w[c][k] * (ya + m * (yb - ya)); }
        if (karhu > 0) { const int j = std::min (koko - 1, (int) (std::floor (p * portaat) / portaat * koko)); double q = 0; for (int k = 0; k < 4; ++k) { const float* a = taulu[k] + (size_t) f * ask; q += w[c][k] * (a[j] + m * (a[ask + (size_t) j] - a[j])); } q = std::round (q * bitit) / bitit; y += karhu * (q - y); }
        return y;
    }
    bool nayte (const Asetus& a, float& L, float& R)
    {
        if (jono >= 0) { env -= 1.0 / (.004 * fs); if (env <= 0) { const bool pois = jonoIrti; kayntiin (a, jono, jonoV, jonoS); if (pois) vaihe = kLoppu; return true; } }
        else if (vaihe == kNousu) { env += (1.25 - env) * aK; if (env >= 1) { env = 1; vaihe = kLasku; } } else if (vaihe == kLasku) env = sus + (env - sus) * dK; else { env *= rK; if (env < 3e-5) { vaihe = kVapaa; return false; } }
        for (int c = 0; c < 2; ++c) { for (int k = 0; k < 4; ++k) w[c][k] += dw[c][k]; keh[c] = std::clamp (keh[c] + dkeh[c], 0.0, Taulut::kKehyksia - 1.001); }
        double y[2] = { osk (0, ph[0]), osk (1, ph[1]) }; if (n_osk == 4) { y[0] = .74 * (y[0] + osk (0, ph[2])); y[1] = .74 * (y[1] + osk (1, ph[3])); } for (int k = 0; k < kOsk; ++k) { ph[k] += inc[k]; if (ph[k] >= 1) ph[k] -= 1; }
        const double mid = .5 * (y[0] + y[1]), si = .5 * (y[0] - y[1]) * levG; subPh += subInc; if (subPh >= 1) subPh -= 1; const double sub = subG > 1e-4 ? .5 * subG * std::sin (2 * kPi * subPh) : 0; double l = mid + si + sub, r = mid - si + sub;
        if (tyyppi >= 0) { kh::Suodin::processPair (suodin[0], suodin[1], (float) l, (float) r, l, r); if (! std::isfinite (l) || ! std::isfinite (r)) { suodin[0].reset(); suodin[1].reset(); l = r = 0; } }
        const double g = env * (.35 + .65 * vel); L += (float) (l * g); R += (float) (r * g); return true;
    }
    double fs = 48000, env = 0, menv = 0, vel = 1, hz0 = 440, rt = 0, vx = 0, vy = 0, subPh = 0, subInc = 0, subG = 0, levG = 0, aK = 1, dK = 0, rK = 0, sus = 1, karhu = 0, portaat = 128, bitit = 256, jonoV = 0;
    double ph[kOsk] {}, inc[kOsk] {}, w[2][4] {}, dw[2][4] {}, keh[2] {}, dkeh[2] {}, koh[5] {}; const float* taulu[4] {}; const Taulut* kentat = nullptr; kh::Suodin suodin[2]; Kohina rng;
    int lask = 0, n_osk = 4, taso = 0, koko = 2048, tyyppi = -2, jono = -1; uint32_t jonoS = 1; bool mnousu = true, eka = true, jonoIrti = false;
};

class Moottori
{
public:
    static constexpr int kAania = 8;
    Nakyma nakyma; kfx::Efektiketju fx;
    void prepare (double rate) { fs = rate; Taulut::get(); for (int i = 0; i < kAania; ++i) aanet[(size_t) i].prepare (fs, i); turva.prepare (fs); tasoG = std::pow (10.0, a.v[pTaso] / 20); pedaali = false; laskuri = 0; }
    void set (const Asetus& q) { a = q; }
    void noteOn (int n, double v)
    {
        Aani* k = nullptr; for (auto& q : aanet) if (q.soi() && q.nuotti == n) k = &q;
        if (! k) for (auto& q : aanet) if (! q.soi()) { k = &q; break; }
        if (! k) for (auto& q : aanet) if (! q.pohjassa && (! k || q.voima() < k->voima())) k = &q;
        if (! k) for (auto& q : aanet) if (! k || q.ika < k->ika) k = &q;
        k->ika = ++jarj; k->aloita (a, n, v, (uint32_t) (n * 2654435761u) ^ (++laskuri * 40503u)); ilmoita (n);
    }
    void noteOff (int n) { for (auto& q : aanet) if (q.nuotti == n && q.pohjassa) { q.pohjassa = false; if (! pedaali) q.irti(); } ilmoita (-1); }
    void sustain (bool on) { pedaali = on; if (! on) for (auto& q : aanet) if (! q.pohjassa) q.irti(); }
    void kaikkiPois() { pedaali = false; for (auto& q : aanet) q.irti(); ilmoita (-1); }
    void bend (double puoli) { taivutus = std::exp2 (puoli / 12); }
    void pyora (double v) { pyo = v; }
    int soivia() const { int n = 0; for (auto& q : aanet) n += q.soi(); return n; }

    void process (float* L, float* R, int n, double bpm, bool soitto, double ppq)
    {
        if (soitto && ! soi) laskuri = 0;      // sama kohta soi aina samalla tavalla, kun soitto alkaa alusta
        soi = soitto; fx.aika (ppq, bpm); for (auto& q : aanet) if (q.soi()) q.process (a, L, R, n, taivutus, pyo, bpm);
        const double tg = std::pow (10.0, a.v[pTaso] / 20), c = 1 - std::exp (-1 / (.01 * fs)); for (int i = 0; i < n; ++i) { tasoG += (tg - tasoG) * c; double l = .6 * L[i], r = .6 * R[i]; fx.process (l, r); L[i] = (float) (l * tasoG); R[i] = (float) (r * tasoG); }
        turva.process (L, R, n);
        for (size_t i = 0; i < aanet.size(); ++i) { auto& p = nakyma.pallo[i]; p.x = (float) aanet[i].px; p.y = (float) aanet[i].py; p.voima = (float) aanet[i].voima(); }
    }
private:
    void ilmoita (int uusin) { int q[8], n = 0; for (auto& x : aanet) if (x.pohjassa) q[n++] = x.nuotti; std::sort (q, q + n); if (n > 0) fx.nuotit (q, n); if (uusin >= 0) fx.nuottiAlkoi (uusin); }
    double fs = 48000, tasoG = 1, taivutus = 1, pyo = 0; bool pedaali = false, soi = false; uint32_t jarj = 0, laskuri = 0; Asetus a; std::array<Aani, kAania> aanet; kh::SafetyChain turva;
};
} // namespace ws
