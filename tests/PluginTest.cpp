// Oikean prosessorin testit ja kuvakaappaukset: PluginTest kansio
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cstdio>
using namespace juce; static int fails = 0; static void check (bool ok, const char* w) { std::printf ("%s %s\n", ok ? "  ok  " : "VIRHE ", w); if (! ok) ++fails; }
static double aja (WavestableProcessor& p, double s, MidiBuffer m = {}) { p.silta.paivitaNyt(); AudioBuffer<float> b (2, 256); double e = 0; const int n = jmax (1, (int) (s * 48000 / 256)); for (int i = 0; i < n; ++i) { p.processBlock (b, m); m.clear(); e += b.getRMSLevel (0, 0, 256); } return e / n; }
static MidiBuffer nuotit (std::initializer_list<int> l, bool on) { MidiBuffer m; for (int n : l) m.addEvent (on ? MidiMessage::noteOn (1, n, .8f) : MidiMessage::noteOff (1, n), 0); return m; }
static bool sama (const ws::Asetus& a, const ws::Asetus& b) { bool s = a.kulma == b.kulma && a.kulku == b.kulku && a.tahti == b.tahti && a.suodin == b.suodin; for (size_t i = 0; i < a.v.size(); ++i) s = s && std::abs (a.v[i] - b.v[i]) < 1e-4; for (size_t i = 0; i < a.reitti.size(); ++i) s = s && std::abs (a.reitti[i].x - b.reitti[i].x) + std::abs (a.reitti[i].y - b.reitti[i].y) < .003f; return s; }
static MouseEvent hiiri (Component& c, float x, float y, int mod, double) { const Point<float> p (x, y); return { Desktop::getInstance().getMainMouseSource(), p, ModifierKeys (mod), 1.0f, 0, 0, 0, 0, &c, &c, Time::getCurrentTime(), p, Time::getCurrentTime(), 1, true }; }
int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File d = File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "render"); d.createDirectory(); WavestableProcessor p; p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
    p.setCurrentProgram (6); check (aja (p, 1, nuotit ({ 57 }, true)) > .02, "soi"); aja (p, 6, nuotit ({ 57 }, false)); check (aja (p, .5) < 1e-4, "hiljenee");
    { MidiBuffer m = nuotit ({ 57 }, true); m.addEvent (MidiMessage::controllerEvent (1, 64, 127), 0); aja (p, .2, m); aja (p, .5, nuotit ({ 57 }, false)); const int s = p.moottori.soivia(); MidiBuffer q; q.addEvent (MidiMessage::controllerEvent (1, 64, 0), 0); aja (p, 3, q); check (s == 1 && p.moottori.soivia() == 0, "pedaali pitää ja päästää"); }
    const auto a = p.asetus(); p.arvo(); const auto b = p.asetus(); check (! sama (a, b) && p.valittu() == -1, "ARVO tekee uuden"); MemoryBlock mb; p.getStateInformation (mb); WavestableProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); check (sama (q.asetus(), b) && q.valittu() == -1 && kh::ui::efektitTekstina (q.apvts) == kh::ui::efektitTekstina (p.apvts), "projekti palautuu"); p.palaa(); check (sama (p.asetus(), a) && p.valittu() == 6, "PALAA tuo edellisen");
    const int alku = ws::ui::theme(); auto* e = static_cast<WavestableEditor*> (p.createEditor());
    { bool sisalla = true; for (auto* c : e->getChildren()) if (! e->getLocalBounds().contains (c->getBounds()) && c->getWidth() > 0 && dynamic_cast<TooltipWindow*> (c) == nullptr) { sisalla = false; std::printf ("   ulkona: %s\n", c->getBounds().toString().toRawUTF8()); } check (sisalla, "kaikki osat ikkunan sisällä"); }
    for (auto* c : e->getChildren()) if (auto* r = dynamic_cast<Ruutu*> (c))
    {
        p.setCurrentProgram (17); r->mouseDown (hiiri (*r, 50, 60, ModifierKeys::leftButtonModifier, 0)); r->mouseDrag (hiiri (*r, 200, 200, ModifierKeys::leftButtonModifier, 0)); r->mouseUp (hiiri (*r, 200, 200, 0, 0)); check (std::abs (p.asetus().v[ws::pX]) < .01 && std::abs (p.asetus().v[ws::pY]) < .01 && p.asetus().kulku == 0, "raahaus siirtää pistettä");
        r->mouseDown (hiiri (*r, 60, 60, ModifierKeys::rightButtonModifier, 0)); for (int i = 1; i <= 40; ++i) { Thread::sleep (2); r->mouseDrag (hiiri (*r, 60 + 7.0f * i, 200 + 130 * std::sin (i * .3f), ModifierKeys::rightButtonModifier, 0)); } r->mouseUp (hiiri (*r, 340, 200, 0, 0)); const auto z = p.asetus(); check (z.kulku == ws::kKierto && z.v[ws::pX] < -.7 && z.reitti[63].x > 1.3f, "oikea nappi piirtää reitin"); check (aja (p, .5, nuotit ({ 40 }, true)) > .01, "piirretty reitti soi"); aja (p, 2, nuotit ({ 40 }, false)); p.palaa(); check (p.asetus().kulku == 0, "PALAA peruu reitin");
    }
    auto kuva = [&] (int ohj, int teema, int sivu, std::initializer_list<int> n, const char* nimi) { p.setCurrentProgram (ohj); ws::ui::setTheme (teema); e->teema(); e->sivu (sivu); MidiBuffer m = nuotit (n, true); for (int i = 0; i < 60; ++i) { aja (p, 1 / 30.0, m); m.clear(); e->pollNow(); } MessageManager::getInstance()->runDispatchLoopUntil (200); const auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); File f = d.getChildFile (nimi); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (im, o); aja (p, 9, nuotit (n, false)); for (int i = 0; i < 40; ++i) e->pollNow(); };
    kuva (3, 4, 0, { 45, 57, 60, 64 }, "wavestable.png"); kuva (12, 15, 0, { 48, 64 }, "solar.png"); kuva (22, 0, 0, { 50, 57, 62 }, "amber.png"); kuva (20, 14, 0, {}, "lcd.png"); kuva (1, 4, 1, {}, "efektit.png"); ws::ui::setTheme (alku); delete e;
    std::printf (fails ? "%d VIRHETTÄ\n" : "Kaikki ok\n", fails); return fails != 0;
}
