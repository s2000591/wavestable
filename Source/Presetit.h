#pragma once
// Presetit.h — tehdassoundit ja arvonta. Tasot mitataan: MoottoriTest tasot > Source/Tasot.inc
#include "Moottori.h"

namespace ws
{
enum Ryhma { rPadi = 0, rLiidi, rRytmi, rBasso, rOuto, rCount };
inline const char* ryhmaNimi (int r) { static const char* n[] = { "Padit", "Liidit ja iskut", "Liikkuvat", "Bassot", "Oudot" }; return n[std::clamp (r, 0, rCount - 1)]; }
struct Preset { const char* nimi; int ryhma; std::array<int, 4> kulma; int kulku, muoto; bool tahti; int suodin; std::array<double, pCount - 1> v; const char* fx; };
constexpr double J (int i) { return i / 9.0; }       // reitin jako: 0 1/16, 1 1/8, 2 1/8., 3 1/4, 4 1/2, 5 1/2., 6..9 = 1, 2, 4, 8 tahtia

// taulut: 0 Analoginen 1 Kurkku 2 Lasi 3 Digi 4 Urku 5 Myrkky 6 Synkka 7 Taitto 8 Pulssi 9 Metalli 10 Bitti 11 Pyyhkäisy 12 Usva 13 Muuntaja 14 Arpa 15 Rinki
// suotimet: 0 pois 1 IR3109 2 Moog 3 SEM 4 Wasp 5 Steiner 6 MS-20 7 MRG 8 Muovi24 9 Kuikka
inline const std::vector<Preset>& presetit()
{
    static const std::vector<Preset> p = {
        //                                                          x    y    syv  syvL  epa  karh lev  sub   rM   rN     cut  res  verho  mA   mD    A    D    S    R
        { "Yövuoro",           rPadi,  { 12, 2, 1, 13 }, kKierto, 0, true,  3, { -.3, -.2, .30, .15, .25, 0,   .70, .15,  .8, J(8),  .66, .10, .12, .75, .75, .72, .70, .80, .76 }, "liike=ensemble:0.5 kaiku=sali:0.4" },
        { "Aaltojen alla",     rPadi,  { 4, 12, 11, 0 }, kEdestakaisin, 1, true, 2, { 0, .2, .45, .25, .35, 0, .80, .20,  .7, J(8),  .58, .15, .15, .80, .80, .78, .70, .85, .80 }, "liike=juno:0.5 kaiku=meri:0.35" },
        { "Lasikatto",         rPadi,  { 2, 12, 4, 2 },  kKierto, 7, true,  8, { .2, -.4, .50, -.3, .20, 0,   .75, 0,    .8, J(7),  .78, .05, 0,   .60, .80, .66, .70, .75, .80 }, "viive=sumu:0.25 kaiku=kukinta:0.4" },
        { "Kuoro kellarissa",  rPadi,  { 1, 12, 1, 4 },  kEdestakaisin, 3, true, 3, { -.5, -.5, .35, .2, .30, 0, .65, .15, 1, J(8),  .70, .08, .05, .70, .70, .70, .65, .85, .74 }, "liike=ensemble:0.4 kaiku=katedraali:0.3" },
        { "Vektori -86",       rPadi,  { 3, 2, 0, 9 },   kKierto, 2, true,  0, { -.6, -.6, .25, .10, .08, .35, .60, .10,  1, J(7),  .80, .05, 0,   .60, .70, .62, .70, .80, .72 }, "liike=juno:0.5 kaiku=levy:0.3" },
        { "Aamu asemalla",     rPadi,  { 0, 11, 12, 8 }, kKerran, 4, false, 1, { 0, 0, .55, .30, .22, 0,   .75, .10,  1, .75,    .60, .18, .25, .85, .85, .80, .70, .90, .82 }, "liike=phaser:0.35 kaiku=sali:0.4" },

        { "Jousiliidi",        rLiidi, { 6, 0, 8, 7 },   kPois, 0, true,    2, { -.5, .3, .35, .30, .45, 0,   .45, .10,  1, .5,     .80, .20, .15, 0,   .55, .15, .60, .75, .45 }, "viive=perus:0.3 kaiku=levy:0.15" },
        { "Hutera kello",      rLiidi, { 2, 9, 15, 2 },  kPois, 0, true,    0, { -.6, -.3, .30, .45, .55, 0,   .55, 0,    1, .5,     .80, .10, 0,   0,   .55, .02, .72, 0,   .72 }, "viive=perus:0.3 kaiku=levy:0.3" },
        { "Näppäilty digi",    rLiidi, { 3, 10, 8, 0 },  kKerran, 3, false, 8, { -.8, -.8, .20, .50, .15, .25, .50, .10,  1, .28,    .62, .22, .45, 0,   .42, .02, .56, .10, .50 }, "viive=digi:0.25 kaiku=huone:0.2" },
        { "Goa-viilto",        rLiidi, { 6, 7, 5, 6 },   kKierto, 0, true,  6, { -.4, 0, .30, .55, .25, 0,   .55, .10,  .8, J(6),  .55, .50, .45, 0,   .50, .05, .55, .45, .42 }, "viive=perus:0.35 kaiku=levy:0.12" },
        { "Huilukone",         rLiidi, { 4, 0, 1, 4 },   kPois, 0, true,    8, { .1, -.5, .10, .12, .40, 0,   .30, 0,    1, .5,     .75, .05, .10, .20, .50, .42, .60, .85, .48 }, "kaiku=kuoro:0.25" },
        { "Lapsuuden Casio",   rLiidi, { 10, 3, 15, 8 }, kKerran, 5, false, 0, { -.8, .7, .45, -.3, .12, .55, .25, 0,    .7, .35,    .80, .10, 0,   0,   .50, .05, .62, .35, .40 }, "liike=juno:0.4 kaiku=jousi:0.15" },

        { "Kulmasta kulmaan",  rRytmi, { 11, 8, 2, 7 },  kKierto, 6, true,  3, { -.8, -.8, .40, .15, .10, 0,   .60, .20,  1, J(6),  .74, .25, .15, 0,   .60, .05, .60, .80, .45 }, "viive=perus:0.25 kaiku=levy:0.2" },
        { "Sahaava kiertue",   rRytmi, { 0, 14, 8, 11 }, kKierto, 2, true,  2, { -.8, -.8, .50, .20, .12, 0,   .70, .15,  1, J(3),  .70, .30, .10, .30, .60, .08, .60, .85, .48 }, "liike=portti:0.6 kaiku=sali:0.2" },
        { "Siksak",            rRytmi, { 7, 3, 9, 6 },   kEdestakaisin, 5, true, 8, { -.8, -.6, .35, 0, .18, .15, .55, .10, 1, J(4), .78, .25, 0, 0, .60, .05, .60, .80, .42 }, "viive=perus:0.3" },
        { "Muuntajan laulu",   rRytmi, { 13, 1, 13, 5 }, kKierto, 1, true,  5, { 0, 0, .30, .30, .28, 0,   .55, .25,  .9, J(5),  .68, .28, .20, .40, .60, .25, .60, .85, .55 }, "viive=kasetti:0.25 kaiku=levy:0.2" },
        { "Hengittävä seinä",  rRytmi, { 12, 0, 11, 6 }, kEdestakaisin, 4, true, 1, { 0, 0, .40, .20, .20, 0, .90, .20, 1, J(6), .66, .20, .15, .50, .70, .30, .60, .90, .60 }, "liike=pumppu:0.6 kaiku=sali:0.25" },

        { "Jousibasso",        rBasso, { 0, 7, 8, 13 },  kPois, 0, true,    2, { -.4, .2, .30, .25, .30, 0,   .15, .55,  1, .5,     .56, .25, .42, 0,   .45, .03, .55, .55, .30 }, "" },
        { "Vektorimurina",     rBasso, { 6, 13, 5, 7 },  kKierto, 0, true,  6, { -.3, .1, .40, .20, .25, .08, .35, .50,  .7, J(4),  .50, .35, .15, 0,   .50, .05, .60, .85, .32 }, "vari=nauha:0.5" },
        { "Kuminauha",         rBasso, { 7, 0, 15, 4 },  kPois, 0, true,    3, { .1, -.6, .15, .55, .60, 0,   .10, .45,  1, .5,     .58, .30, .25, 0,   .45, .03, .55, .25, .32 }, "" },

        { "50 Hz",             rOuto,  { 13, 13, 9, 15 },kKierto, 1, false, 0, { -.2, -.6, .45, .20, .40, .05, .60, .40, .6, .90,    .80, .10, 0,   .80, .80, .60, .70, 1,   .70 }, "outo=raepilvi:0.2 kaiku=mustaaukko:0.3" },
        { "Hengenvaara",       rOuto,  { 13, 5, 10, 9 }, kKierto, 6, true,  5, { .2, .2, .70, -.4, .75, .35, .80, .20,   .9, J(3),  .76, .45, 0,   0,   .60, .05, .60, .85, .50 }, "vari=murska:0.25 viive=rae:0.3" },
        { "Jousi poikki",      rOuto,  { 15, 2, 7, 1 },  kPois, 0, true,    3, { 0, 0, .50, .30, 1.0, 0,   .85, 0,    1, .5,     .75, .20, 0,   .30, .70, .30, .60, .80, .68 }, "viive=sointu:0.3 kaiku=valo:0.35" },
        { "Radio Juupajoki",   rOuto,  { 1, 14, 3, 1 },  kEdestakaisin, 6, true, 4, { -.5, -.2, .50, .25, .50, .45, .50, 0, .9, J(4), .66, .50, .10, .20, .60, .15, .60, .80, .55 }, "liike=siirto:0.3 kaiku=jousi:0.3" },
    };
    return p;
}
inline const std::vector<double>& tasot()
{
    static const std::vector<double> t = {
#include "Tasot.inc"
    };
    return t;
}
struct Soundi { Asetus a; std::string fx; };
inline Soundi preset (int i)
{
    const auto& q = presetit()[(size_t) std::clamp (i, 0, (int) presetit().size() - 1)]; Soundi s; s.a.kulma = q.kulma; s.a.kulku = q.kulku; s.a.tahti = q.tahti; s.a.suodin = q.suodin; s.fx = q.fx;
    for (size_t k = 0; k < q.v.size(); ++k) s.a.v[k] = q.v[k]; s.a.reitti = valmis (q.muoto); nollaa (s.a.reitti); s.a.v[pTaso] = i < (int) tasot().size() ? tasot()[(size_t) i] : 0; return s;
}
// Taso, jolla soundi on yhtä kova kuin muut (dB). Mitataan efektien kanssa; padeista vasta nousun jälkeen.
inline double tasausDb (const Soundi& s, bool basso)
{
    constexpr double fs = 48000; auto m = std::make_unique<Moottori>(); Asetus a = s.a; a.v[pTaso] = -18; const auto t = kfx::EfektiTila::lue (s.fx); m->set (a); m->prepare (fs); m->fx.rakenna (t); m->fx.prepare (fs); m->fx.aseta (t);
    const double alku = std::min (4.0, .7 * attackS (a.v[pA])), loppu = alku + 2.0; for (int n : { 57, 60, 64 }) m->noteOn (basso ? n - 24 : n, .8); if (basso) for (int n : { 36, 40 }) m->noteOff (n);
    float L[256], R[256]; double lp = 0, huippuE = 0, pk = 1e-6, jakso = 0; int laskuri = 0; const int lohkoja = (int) (loppu * fs / 256);
    for (int b = 0; b < lohkoja; ++b)
    {
        std::fill (L, L + 256, 0.f); std::fill (R, R + 256, 0.f); m->process (L, R, 256, 120, true, b * 256 / fs * 2); for (int i = 0; i < 256; ++i) { const double x = .5 * (L[i] + R[i]), y = .5 * (L[i] - R[i]); lp += (x - lp) * .0157; const double h = x - .8 * lp; jakso += h * h + y * y; pk = std::max ({ pk, (double) std::abs (L[i]), (double) std::abs (R[i]) }); }
        if (++laskuri == 75) { huippuE = std::max (huippuE, jakso / (75 * 256)); jakso = 0; laskuri = 0; }      // kovin 0,4 s
    }
    return std::clamp (-18 + std::min (-19.0 - 10 * std::log10 (huippuE + 1e-12), -4.0 - 20 * std::log10 (pk)), -30.0, 18.0);
}
// ARVO: pohjana saman ryhmän preseti, kulmat ja reitti vaihtuvat, nupit liikkuvat vähän. Pysyy soitettavana.
inline Soundi arvo (int ryhma, uint32_t siemen)
{
    Kohina r { siemen * 2654435761u | 1u }; for (int i = 0; i < 8; ++i) r(); auto u = [&r] { return .5 + .5 * r(); }; auto yksi = [&u] (int n) { return std::min (n - 1, (int) (u() * n)); };
    std::vector<int> v; for (size_t i = 0; i < presetit().size(); ++i) if (presetit()[i].ryhma == ryhma) v.push_back ((int) i); auto s = preset (v[(size_t) yksi ((int) v.size())]); const auto t = preset (v[(size_t) yksi ((int) v.size())]); auto& a = s.a;
    for (auto& k : a.kulma) { const double p = u(); if (p < .45) k = yksi (Taulut::kTauluja); else if (p < .7) k = t.a.kulma[(size_t) yksi (4)]; }
    for (int k : { (int) pSyvyys, (int) pSyvLiike, (int) pEpa, (int) pLeveys, (int) pReso, (int) pVerho, (int) pMD, (int) pD }) { const auto& m = maaritykset()[(size_t) k]; a.v[(size_t) k] = std::clamp (a.v[(size_t) k] + .35 * (t.a.v[(size_t) k] - a.v[(size_t) k]) + .10 * r(), m.lo, m.hi); } a.v[pCut] = std::clamp (a.v[pCut] + .07 * r(), .35, 1.0);
    if (ryhma == rPadi || ryhma == rRytmi || u() < .4) { if (a.kulku == kPois) { a.kulku = 1 + yksi (3); a.tahti = true; a.v[pRNopeus] = J (4 + yksi (4)); } if (u() < .5) a.reitti = valmis (yksi (kValmiita)); else { const double p1 = 6 * u(), p2 = 6 * u(); const int n1 = 1 + yksi (2), n2 = 1 + yksi (3); for (int k = 0; k < kPisteita; ++k) { const double w = 2 * kPi * k / kPisteita; a.reitti[(size_t) k] = { (float) (.55 * std::sin (n1 * w + p1) + .3 * std::sin (n2 * w + p2)), (float) (.55 * std::cos (n2 * w + p1) + .3 * std::cos (n1 * w - p2)) }; } } const auto p = nollaa (a.reitti); a.v[pX] = std::clamp ((double) p.x, -1., 1.); a.v[pY] = std::clamp ((double) p.y, -1., 1.); }
    else { a.v[pX] = .8 * r(); a.v[pY] = .8 * r(); }
    if (u() < .4) s.fx = t.fx; a.v[pTaso] = tasausDb (s, ryhma == rBasso); return s;
}
} // namespace ws
