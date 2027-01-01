#include "PluginEditor.h"
using namespace juce;
namespace ui = ws::ui;
static const char* kKulmat[4] = { "kulma_a", "kulma_b", "kulma_c", "kulma_d" };

// ===============================================================================================================
void Ruutu::siirra (const MouseEvent& e)
{
    const auto p = pisteeksi (e.position); for (auto [id, v] : { std::pair { "x", p.x }, std::pair { "y", p.y } }) { auto* q = proc.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
}
void Ruutu::mouseDown (const MouseEvent& e)
{
    vedossa = piirto || e.mods.isPopupMenu(); raahaa = ! vedossa;
    if (vedossa) { veto.clear(); veto.push_back ({ Time::getMillisecondCounterHiRes(), pisteeksi (e.position) }); } else { for (auto* id : { "x", "y" }) proc.apvts.getParameter (id)->beginChangeGesture(); siirra (e); }
}
void Ruutu::mouseDrag (const MouseEvent& e) { if (vedossa) { veto.push_back ({ Time::getMillisecondCounterHiRes(), pisteeksi (e.position) }); repaint(); } else if (raahaa) siirra (e); }
void Ruutu::mouseUp (const MouseEvent&)
{
    if (raahaa) { raahaa = false; for (auto* id : { "x", "y" }) proc.apvts.getParameter (id)->endChangeGesture(); return; }
    if (! vedossa) return; vedossa = false; float matka = 0; for (size_t i = 1; i < veto.size(); ++i) matka += std::hypot (veto[i].p.x - veto[i - 1].p.x, veto[i].p.y - veto[i - 1].p.y);
    if (veto.size() < 3 || matka < .08f) { veto.clear(); repaint(); return; }
    // tasaisin aikavälein: käden nopeus säilyy
    ws::Reitti r; const double t0 = veto.front().t, kesto = jmax (1.0, veto.back().t - t0); size_t j = 0;
    for (int k = 0; k < ws::kPisteita; ++k) { const double t = t0 + kesto * k / (ws::kPisteita - 1); while (j + 2 < veto.size() && veto[j + 1].t < t) ++j; const auto &u = veto[j], &v = veto[j + 1]; const float f = (float) jlimit (0.0, 1.0, (t - u.t) / jmax (1e-3, v.t - u.t)); r[(size_t) k] = { u.p.x + f * (v.p.x - u.p.x), u.p.y + f * (v.p.y - u.p.y) }; }
    proc.talleta(); const auto p = ws::nollaa (r); proc.set ("x", p.x); proc.set ("y", p.y); proc.set ("rmaara", 1); proc.asetaReitti (r); if (proc.asetus().kulku == ws::kPois) proc.set ("kulku", ws::kKierto);
    if (! proc.asetus().tahti) proc.set ("rnopeus", jlimit (0.0, 1.0, std::log (kesto * .001 / .08) / std::log (400.0))); veto.clear(); piirto = false; if (piirretty) piirretty(); repaint();
}
void Ruutu::mouseDoubleClick (const MouseEvent&) { proc.set ("x", 0); proc.set ("y", 0); }
void Ruutu::poll()
{
    const auto b = proc.asetus(); bool muuttui = b.v != a.v || b.kulma != a.kulma || b.kulku != a.kulku; for (size_t i = 0; i < b.reitti.size() && ! muuttui; ++i) muuttui = b.reitti[i].x != a.reitti[i].x || b.reitti[i].y != a.reitti[i].y; a = b; bool soi = false;
    for (size_t i = 0; i < hannat.size(); ++i) { auto& h = hannat[i]; const auto& p = proc.moottori.nakyma.pallo[i]; if (p.voima > 1e-3f) { h.push_back ({ p.x.load(), p.y.load() }); soi = true; if (h.size() > 26) h.pop_front(); } else if (! h.empty()) { h.pop_front(); soi = true; } }
    if (muuttui || soi || eloa) repaint(); eloa = soi;
}
void Ruutu::paint (Graphics& g)
{
    const auto b = ui::base(); const auto r = alue(); std::array<Colour, 4> v; for (int i = 0; i < 4; ++i) { const auto p = ui::area (i); v[(size_t) i] = p.colored ? p.mid : b.mid; }
    if (! tausta.isValid()) { tausta = Image (Image::RGB, 48, 48, true); for (int y = 0; y < 48; ++y) for (int x = 0; x < 48; ++x) { const float s = x / 47.0f, t = y / 47.0f; tausta.setPixelAt (x, y, b.bg.interpolatedWith (v[0].interpolatedWith (v[1], s).interpolatedWith (v[3].interpolatedWith (v[2], s), t), .05f + .20f * jmin (1.0f, 2 * ((s - .5f) * (s - .5f) + (t - .5f) * (t - .5f))))); } }
    g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (tausta, r); const float d[] = { 2, 5 }; g.setColour (b.dim.withAlpha (.7f)); g.drawDashedLine ({ r.getCentreX(), r.getY(), r.getCentreX(), r.getBottom() }, d, 2); g.drawDashedLine ({ r.getX(), r.getCentreY(), r.getRight(), r.getCentreY() }, d, 2);
    // seuraa kovinta nuottia, hiljaisuudessa pistettä
    double x = a.v[ws::pX], y = a.v[ws::pY]; float kovin = 1e-3f; for (auto& p : proc.moottori.nakyma.pallo) if (p.voima > kovin) { kovin = p.voima; x = p.x; y = p.y; }
    const auto w = ws::osuudet (x, y); const auto& T = ws::Taulut::get(); Path aalto; for (int i = 0; i <= 200; ++i) { const double t = i / 100.0; double s = 0; for (size_t k = 0; k < 4; ++k) s += w[k] * T.arvo (a.kulma[k], a.v[ws::pSyvyys], t); const Point<float> q { r.getX() + r.getWidth() * (float) i / 200.0f, r.getCentreY() - r.getHeight() * .30f * (float) s }; if (i) aalto.lineTo (q); else aalto.startNewSubPath (q); }
    { Graphics::ScopedSaveState ss (g); g.reduceClipRegion (r.toNearestInt()); g.setColour (b.mid.withAlpha (.28f)); g.strokePath (aalto, PathStrokeType (1.4f)); }
    // reitti
    if (a.kulku != ws::kPois && ! vedossa) { Path p; const double m = a.v[ws::pRMaara]; for (int i = 0; i < ws::kPisteita; ++i) { const auto q = ruudulle (jlimit (-1.0, 1.0, a.v[ws::pX] + m * a.reitti[(size_t) i].x), jlimit (-1.0, 1.0, a.v[ws::pY] + m * a.reitti[(size_t) i].y)); if (i) p.lineTo (q); else p.startNewSubPath (q); } if (a.kulku == ws::kKierto) p.closeSubPath(); g.setColour (b.bright.withAlpha (.12f)); g.strokePath (p, PathStrokeType (6.0f, PathStrokeType::curved)); g.setColour (b.bright.withAlpha (.55f)); g.strokePath (p, PathStrokeType (1.5f, PathStrokeType::curved)); }
    if (vedossa) { Path p; for (size_t i = 0; i < veto.size(); ++i) { const auto q = ruudulle (veto[i].p.x, veto[i].p.y); if (i) p.lineTo (q); else p.startNewSubPath (q); } g.setColour (b.bright); g.strokePath (p, PathStrokeType (2.2f, PathStrokeType::curved)); }
    for (size_t i = 0; i < hannat.size(); ++i) { const auto& h = hannat[i]; if (h.empty()) continue; const float voima = proc.moottori.nakyma.pallo[i].voima; const auto o = ws::osuudet (h.back().x, h.back().y); float R = 0, G = 0, B = 0, s = 0; for (size_t k = 0; k < 4; ++k) { const float q = (float) o[k]; R += q * v[k].getFloatRed(); G += q * v[k].getFloatGreen(); B += q * v[k].getFloatBlue(); s += q; } const auto c = Colour::fromFloatRGBA (R / s, G / s, B / s, 1);
        for (size_t k = 1; k < h.size(); ++k) { g.setColour (c.withAlpha (.5f * (float) k / (float) h.size())); g.drawLine ({ ruudulle (h[k - 1].x, h[k - 1].y), ruudulle (h[k].x, h[k].y) }, 1.0f + 3.0f * (float) k / (float) h.size()); }
        const auto q = ruudulle (h.back().x, h.back().y); const float z = 5 + 6 * voima; g.setColour (c.withAlpha (.25f)); g.fillEllipse (Rectangle<float> (z * 3, z * 3).withCentre (q)); g.setColour (c.interpolatedWith (b.bright, .55f)); g.fillEllipse (Rectangle<float> (z, z).withCentre (q)); }
    const auto q = ruudulle (a.v[ws::pX], a.v[ws::pY]); g.setColour (b.bright); g.drawEllipse (Rectangle<float> (18, 18).withCentre (q), 2.0f); g.drawLine (q.x - 15, q.y, q.x - 6, q.y); g.drawLine (q.x + 6, q.y, q.x + 15, q.y); g.drawLine (q.x, q.y - 15, q.x, q.y - 6); g.drawLine (q.x, q.y + 6, q.x, q.y + 15);
    ui::glowFrame (g, r, b.colored ? b.mid : b.dim, b.colored, 4.0f); g.setFont (ui::title (26.0f)); static const char* n[4] = { "A", "B", "C", "D" }; for (int i = 0; i < 4; ++i) { g.setColour (v[(size_t) i]); g.drawText (n[i], r.reduced (9, 4), i == 0 ? Justification::topLeft : i == 1 ? Justification::topRight : i == 2 ? Justification::bottomRight : Justification::bottomLeft, false); }
    if (piirto || vedossa) { g.setFont (ui::mono (13.0f, true)); g.setColour (b.bright); g.drawText (u8 ("Piirrä reitti hiirellä"), r.reduced (40, 10), Justification::centredTop, false); }
}
void Kulma::paint (Graphics& g)
{
    const auto p = ui::palOf (*this); const auto r = getLocalBounds().toFloat().reduced (2); g.setColour (ui::panelOf (p).withAlpha (.5f)); g.fillRoundedRectangle (r, 4); const auto& T = ws::Taulut::get(); const int n = 9;
    auto viiva = [&] (double s, float y, float w, Colour c, float pak) { Path q; for (int i = 0; i <= 90; ++i) { const Point<float> z { r.getX() + 12 + w + (r.getWidth() - 46) * (float) i / 90.0f, y - r.getHeight() * .14f * (float) T.arvo (taulu, s, i / 90.0) }; if (i) q.lineTo (z); else q.startNewSubPath (z); } g.setColour (c); g.strokePath (q, PathStrokeType (pak, PathStrokeType::curved)); };
    Graphics::ScopedSaveState ss (g); g.reduceClipRegion (getLocalBounds().reduced (3)); auto kohta = [&] (double s) { return r.getY() + r.getHeight() * (float) (.74 - .48 * s); };
    for (int i = n - 1; i >= 0; --i) { const double s = i / (double) (n - 1); viiva (s, kohta (s), 22 * (float) s, p.mid.withAlpha (.28f), 1.0f); } viiva (syvyys, kohta (syvyys), 22 * (float) syvyys, p.bright.withAlpha (.45f + .55f * (float) osuus), 2.0f);
    g.setColour (p.mid.withAlpha (.25f)); g.fillRect (r.getX() + 8, r.getBottom() - 9, r.getWidth() - 16, 3.0f); g.setColour (p.mid); g.fillRect (r.getX() + 8, r.getBottom() - 9, (r.getWidth() - 16) * (float) jmin (1.0, osuus), 3.0f);
}

// ===============================================================================================================
void WavestableEditor::nuppi (int p, const String& nimi, const String& ohje, int alue)
{
    auto k = std::make_unique<Nuppi>(); k->s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag); k->s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0); k->s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true); k->s.setTooltip (ohje);
    k->l.setText (nimi, dontSendNotification); k->l.setFont (ui::mono (12.0f, true)); k->l.setJustificationType (Justification::centred); k->l.setInterceptsMouseClicks (false, false); k->l.setMinimumHorizontalScale (.8f); k->l.setBorderSize ({}); soittoon (k->l, alue); soittoon (k->s, alue);
    const auto id = ws::maaritykset()[(size_t) p].id; k->a = std::make_unique<Tila::SliderAttachment> (proc.apvts, id, k->s); auto* q = proc.apvts.getParameter (id); k->s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); nupit[p] = std::move (k);
}
void WavestableEditor::valikko (Valikko& v, const String& id, const String& ohje, int alue, bool nuolet)
{
    v.c.addItemList (dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id))->choices, 1); v.a = std::make_unique<Tila::ComboBoxAttachment> (proc.apvts, id, v.c); v.c.setTooltip (ohje); soittoon (v.c, alue); if (! nuolet) return;
    v.ed.setButtonText (u8 ("\xe2\x97\x80")); v.se.setButtonText (u8 ("\xe2\x96\xb6")); auto* c = &v.c; auto s = [c] (int d) { const int n = c->getNumItems(); c->setSelectedItemIndex ((c->getSelectedItemIndex() + d + n) % n); }; v.ed.onClick = [s] { s (-1); }; v.se.onClick = [s] { s (1); }; soittoon (v.ed, alue); soittoon (v.se, alue);
}
void WavestableEditor::pane (int p, int x, int y, int k) { auto& n = *nupit.at (p); n.s.setBounds (x, y, k, k); n.l.setBounds (x - 10, y + k, k + 20, 16); }
void WavestableEditor::ryhma (GroupComponent& g, const String& t, int alue, int x, int y, int w, int h) { g.setText (t); ui::setArea (g, alue); g.setBounds (x, y, w, h); }

WavestableEditor::WavestableEditor (WavestableProcessor& p) : AudioProcessorEditor (p), proc (p), ruutu (p), efektit (p.apvts), koskettimet (p.nappaimet, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look); for (auto* g : { &gAalto, &gReitti, &gSuodin, &gLiike, &gAani, &gLoppu }) soittoon (*g, 0);
    for (int i = 0; i < 4; ++i) { valikko (kulmaV[i], kKulmat[i], "Aaltotaulu kulmassa " + String::charToString ((juce_wchar) ('A' + i)) + ".", i); auto* c = &kulmaV[i].c; kulma[i].siirra = [c] (int d) { const int n = c->getNumItems(); c->setSelectedItemIndex ((c->getSelectedItemIndex() + d + n) % n); }; kulma[i].setTooltip (u8 ("Taulun kehykset. Kirkas viiva on nykyinen syvyys, palkki kulman osuus soinnista. Hiiren rulla vaihtaa taulua.")); soittoon (kulma[i], i); }
    soittoon (ruutu, 5); ruutu.setTooltip (u8 ("Raahaa pistettä: se sekoittaa neljää kulmaa.\nOikea nappi piirtää reitin. Kaksoisklikkaus palauttaa keskelle.")); ruutu.piirretty = [this] { piirra.setToggleState (false, dontSendNotification); };

    nuppi (ws::pEpa, u8 ("EPÄVAKAUS"), u8 ("Piste on jousen päässä. Nollassa se tottelee tarkasti. Oikealle jousi löystyy: piste heiluu yli, ajelehtii ja vetää virettä mukanaan. Jokainen nuotti horjuu omalla tavallaan."), 5);
    nuppi (ws::pSyvyys, "SYVYYS", u8 ("Selaa kaikkien neljän taulun kehyksiä yhtä aikaa. Modulaatiopyörä lisää syvyyttä."), 5);
    nuppi (ws::pSyvLiike, "SYV. LIIKE", u8 ("Kuinka paljon liikeverho siirtää syvyyttä."), 5); nuppi (ws::pKarheus, "KARHEUS", u8 ("Vanhan digitaalisen syntikan portaat ja laskostuminen. Nollassa ääni on puhdas."), 5);
    nuppi (ws::pLeveys, "LEVEYS", u8 ("Stereo ja epävireiset kaksoisäänet. Nolla on täysin mono."), 5); nuppi (ws::pSub, "SUB", u8 ("Siniaalto oktaavia alempana."), 5);
    nuppi (ws::pRMaara, u8 ("MÄÄRÄ"), u8 ("Kuinka suurena reitti kuljetaan. 100 = niin kuin se on piirretty."), 3); nuppi (ws::pRNopeus, "KIERROS", u8 ("Yhden kierroksen pituus: nuottiarvo tai aika."), 3);
    nuppi (ws::pCut, "CUTOFF", u8 ("Suotimen rajataajuus."), 1); nuppi (ws::pReso, "RESO", u8 ("Suotimen resonanssi."), 1); nuppi (ws::pVerho, "VERHO", u8 ("Kuinka paljon liikeverho avaa (oikealle) tai sulkee (vasemmalle) suodinta."), 1);
    nuppi (ws::pMA, "ATTACK", u8 ("Liikeverhon nousu. Ohjaa suodinta ja syvyyttä."), 2); nuppi (ws::pMD, "DECAY", u8 ("Liikeverhon lasku takaisin nollaan."), 2);
    nuppi (ws::pA, "ATTACK", u8 ("Äänen nousu."), 0); nuppi (ws::pD, "DECAY", u8 ("Lasku sustainin tasolle."), 0); nuppi (ws::pS, "SUSTAIN", u8 ("Taso, jolla pidetty nuotti soi."), 0); nuppi (ws::pR, "RELEASE", u8 ("Häntä koskettimen noustua."), 0); nuppi (ws::pTaso, "TASO", u8 ("Lopputaso. Valmiit ja arvotut soundit on tasattu yhtä koviksi."), 4);
    nupit.at (ws::pRNopeus)->s.textFromValueFunction = [this] (double v) { return tahdissa ? String (ws::jakoNimi (v)) : String (ws::kierrosS (v), 2) + " s"; };
    valikko (suodin, "suodin", "Suotimen malli kirjastosta.", 1); valikko (kulku, "kulku", u8 ("Kuinka nuotti kulkee reitin: kerran ja jää loppuun, kiertää ympyrää tai edestakaisin."), 3, false);
    valmisV.setTextWhenNothingSelected ("Valmiit reitit"); for (int i = 0; i < ws::kValmiita; ++i) valmisV.addItem (u8 (ws::valmisNimi (i)), i + 1); valmisV.setTooltip (u8 ("Valitse valmis reitti. Sen voi siirtää raahaamalla pistettä.")); valmisV.onChange = [this] { const int i = valmisV.getSelectedItemIndex(); if (i < 0) return; proc.talleta(); auto r = ws::valmis (i); const auto a = ws::nollaa (r); proc.set ("x", a.x); proc.set ("y", a.y); proc.asetaReitti (r); if (proc.asetus().kulku == ws::kPois) proc.set ("kulku", ws::kKierto); valmisV.setSelectedId (0, dontSendNotification); }; soittoon (valmisV, 3);
    piirra.setButtonText (u8 ("PIIRRÄ")); piirra.setClickingTogglesState (true); piirra.onClick = [this] { ruutu.piirto = piirra.getToggleState(); ruutu.repaint(); }; piirra.setTooltip (u8 ("Piirrä oma reitti ruutuun yhdellä vedolla. Käden nopeus säilyy. Oikea hiirennappi piirtää aina.")); soittoon (piirra, 3);
    tahti.setButtonText ("TAHTI"); tahti.setClickingTogglesState (true); tahtiA = std::make_unique<Tila::ButtonAttachment> (proc.apvts, "tahti", tahti); tahti.setTooltip (u8 ("Kierros isännän tempossa. Pois päältä: aika sekunteina, ja piirretty reitti kestää yhtä kauan kuin piirtäminen.")); soittoon (tahti, 3);

    int r = -1; for (int i = 0; i < proc.getNumPrograms(); ++i) { const auto& q = ws::presetit()[(size_t) i]; if (q.ryhma != r) { r = q.ryhma; presetV.addSectionHeading (u8 (ws::ryhmaNimi (r))); } presetV.addItem (u8 (q.nimi), i + 1); } presetV.setTextWhenNothingSelected ("Arvottu"); presetV.onChange = [this] { if (presetV.getSelectedId() > 0) proc.valitse (presetV.getSelectedId() - 1); }; addAndMakeVisible (presetV);
    auto askel = [this] (int d) { const int n = proc.getNumPrograms(); proc.valitse ((jmax (0, proc.valittu()) + d + n) % n); }; pEd.setButtonText (u8 ("\xe2\x97\x80")); pSe.setButtonText (u8 ("\xe2\x96\xb6")); pEd.onClick = [askel] { askel (-1); }; pSe.onClick = [askel] { askel (1); };
    arvo.setButtonText ("ARVO"); arvo.setTooltip (u8 ("Uusi soundi samasta ryhmästä: kulmat ja reitti vaihtuvat, taso pysyy.")); arvo.onClick = [this] { proc.arvo(); }; palaa.setButtonText ("PALAA"); palaa.setTooltip (u8 ("Edellinen soundi tai reitti (50 askelta).")); palaa.onClick = [this] { proc.palaa(); };
    sivut[0].setButtonText ("SOITTO"); sivut[1].setButtonText ("EFEKTIT"); for (int i = 0; i < 2; ++i) sivut[i].onClick = [this, i] { sivu (i); }; for (auto* c : std::initializer_list<Component*> { &pEd, &pSe, &arvo, &palaa, &sivut[0], &sivut[1] }) addAndMakeVisible (c);
    for (int i = 0; i < ui::numThemes(); ++i) teemaV.addItem (ui::themeName (i), i + 1); teemaV.setSelectedItemIndex (ui::theme(), dontSendNotification); teemaV.onChange = [this] { ui::setTheme (teemaV.getSelectedItemIndex()); teema(); }; addAndMakeVisible (teemaV);
    efektit.asetaFontti (ui::mono (12.0f)); efektit.ennenMuutosta = [this] { proc.talleta(); }; addChildComponent (efektit);
    koskettimet.setAvailableRange (24, 107); koskettimet.setOctaveForMiddleC (5); koskettimet.setScrollButtonsVisible (false); addAndMakeVisible (koskettimet); sivu (0); setSize (1040, 680); teema(); startTimerHz (30); timerCallback();
}
WavestableEditor::~WavestableEditor() { stopTimer(); setLookAndFeel (nullptr); }
void WavestableEditor::sivu (int s) { for (auto* c : soitto) c->setVisible (s == 0); efektit.setVisible (s == 1); for (int i = 0; i < 2; ++i) sivut[i].setToggleState (i == s, dontSendNotification); }
void WavestableEditor::teema()
{
    look.refresh(); const auto p = ui::base(); for (auto& n : nupit) n.second->l.setColour (Label::textColourId, ui::palOf (n.second->l).bright); for (auto* c : efektit.getChildren()) if (auto* l = dynamic_cast<Label*> (c)) l->setColour (Label::textColourId, ui::palOf (*l).mid);
    using K = MidiKeyboardComponent; koskettimet.setColour (K::whiteNoteColourId, p.mid.interpolatedWith (p.bright, .6f)); koskettimet.setColour (K::blackNoteColourId, ui::light() ? p.mid : p.bg); koskettimet.setColour (K::keySeparatorLineColourId, p.dim); koskettimet.setColour (K::keyDownOverlayColourId, ui::area (0).mid); koskettimet.setColour (K::mouseOverKeyOverlayColourId, ui::area (0).mid.withAlpha (.3f)); koskettimet.setColour (K::textLabelColourId, p.bg); koskettimet.setColour (K::shadowColourId, Colours::transparentBlack);
    ruutu.teema(); sendLookAndFeelChange(); repaint();
}
void WavestableEditor::paint (Graphics& g)
{
    g.fillAll (ui::base().bg); g.setColour (ui::base().bright); g.setFont (ui::title (40.0f)); g.drawText ("WAVESTABLE", 14, 3, 180, 42, Justification::centredLeft, false); g.setColour (ui::base().mid); g.setFont (ui::mono (11.5f)); g.drawText ("v" WS_VERSION, 190, 20, 50, 16, Justification::centredLeft, false);
}
void WavestableEditor::resized()
{
    pEd.setBounds (244, 11, 24, 28); presetV.setBounds (272, 11, 204, 28); pSe.setBounds (480, 11, 24, 28); arvo.setBounds (516, 11, 70, 28); palaa.setBounds (590, 11, 74, 28); sivut[0].setBounds (684, 11, 88, 28); sivut[1].setBounds (776, 11, 88, 28); teemaV.setBounds (910, 12, 118, 26);
    const int kx[4] = { 10, 606, 606, 10 }, ky[4] = { 52, 52, 252, 252 }; for (int i = 0; i < 4; ++i) { kulmaV[i].ed.setBounds (kx[i], ky[i], 24, 24); kulmaV[i].c.setBounds (kx[i] + 28, ky[i], 132, 24); kulmaV[i].se.setBounds (kx[i] + 164, ky[i], 24, 24); kulma[i].setBounds (kx[i] - 2, ky[i] + 28, 192, 164); }
    ruutu.setBounds (202, 46, 400, 400); ryhma (gAalto, "AALTO", 5, 800, 42, 232, 406); pane (ws::pEpa, 812, 64, 100); pane (ws::pSyvyys, 920, 64, 100); pane (ws::pSyvLiike, 824, 206, 78); pane (ws::pKarheus, 932, 206, 78); pane (ws::pLeveys, 824, 326, 78); pane (ws::pSub, 932, 326, 78);
    const int y = 452, h = 148; ryhma (gReitti, "REITTI", 3, 8, y, 300, h); kulku.c.setBounds (22, y + 26, 134, 26); valmisV.setBounds (22, y + 58, 134, 26); piirra.setBounds (22, y + 92, 66, 28); tahti.setBounds (92, y + 92, 64, 28); pane (ws::pRMaara, 168, y + 38, 60); pane (ws::pRNopeus, 236, y + 38, 60);
    ryhma (gSuodin, "SUODIN", 1, 312, y, 216, h); suodin.ed.setBounds (324, y + 22, 22, 24); suodin.c.setBounds (350, y + 22, 140, 24); suodin.se.setBounds (494, y + 22, 22, 24); pane (ws::pCut, 322, y + 56, 60); pane (ws::pReso, 390, y + 56, 60); pane (ws::pVerho, 458, y + 56, 60);
    ryhma (gLiike, "LIIKEVERHO", 2, 532, y, 146, h); pane (ws::pMA, 542, y + 42, 60); pane (ws::pMD, 608, y + 42, 60); ryhma (gAani, u8 ("ÄÄNI"), 0, 682, y, 270, h); int x = 690; for (int p : { ws::pA, ws::pD, ws::pS, ws::pR }) { pane (p, x, y + 42, 60); x += 65; } ryhma (gLoppu, "LOPPU", 4, 956, y, 76, h); pane (ws::pTaso, 964, y + 42, 60);
    efektit.setBounds (10, 50, 1024, 550); koskettimet.setBounds (12, 606, 1016, 64); koskettimet.setKeyWidth (1016.0f / 49.0f);
}
void WavestableEditor::timerCallback()
{
    const auto a = proc.asetus(); palaa.setEnabled (proc.voiPalata()); if (proc.valittu() != valittu) { valittu = proc.valittu(); presetV.setSelectedId (valittu + 1, dontSendNotification); } if (a.tahti != tahdissa) { tahdissa = a.tahti; auto& s = nupit.at (ws::pRNopeus)->s; s.updateText(); s.repaint(); }
    if (! sivut[0].getToggleState()) return; ruutu.poll(); const bool on = a.suodin > 0; for (int p : { ws::pCut, ws::pReso, ws::pVerho }) nupit.at (p)->s.setEnabled (on); const bool re = a.kulku != ws::kPois; for (int p : { ws::pRMaara, ws::pRNopeus }) nupit.at (p)->s.setEnabled (re);
    double x = a.v[ws::pX], y = a.v[ws::pY]; float k = 1e-3f; for (auto& p : proc.moottori.nakyma.pallo) if (p.voima > k) { k = p.voima; x = p.x; y = p.y; } const auto o = ws::osuudet (x, y); double s = 0; for (double q : o) s += q; for (size_t i = 0; i < 4; ++i) { auto& q = kulma[i]; const double u = o[i] / s; if (q.taulu != a.kulma[i] || q.syvyys != a.v[ws::pSyvyys] || std::abs (q.osuus - u) > .004) { q.taulu = a.kulma[i]; q.syvyys = a.v[ws::pSyvyys]; q.osuus = u; q.repaint(); } }
}
