#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <deque>
#include <map>
#include "PluginProcessor.h"
#include "ui/Look.h"

// Ruutu: neljä kulmaa, piste, reitti ja jokaisen soivan nuotin oma pallo. Taustalla sekoitettu aaltomuoto.
class Ruutu : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Ruutu (WavestableProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void poll();
    void teema() { tausta = {}; repaint(); }
    bool piirto = false; std::function<void()> piirretty;
private:
    juce::Rectangle<float> alue() const { return getLocalBounds().toFloat().reduced (14.0f); }
    juce::Point<float> ruudulle (double x, double y) const { const auto r = alue(); return { r.getX() + r.getWidth() * (float) (.5 + .5 * x), r.getY() + r.getHeight() * (float) (.5 + .5 * y) }; }
    ws::Piste pisteeksi (juce::Point<float> p) const { const auto r = alue(); return { juce::jlimit (-1.0f, 1.0f, 2 * (p.x - r.getX()) / r.getWidth() - 1), juce::jlimit (-1.0f, 1.0f, 2 * (p.y - r.getY()) / r.getHeight() - 1) }; }
    void siirra (const juce::MouseEvent&);
    struct Veto { double t; ws::Piste p; };
    WavestableProcessor& proc; juce::Image tausta; std::vector<Veto> veto; bool vedossa = false, raahaa = false; std::array<std::deque<juce::Point<float>>, 8> hannat; ws::Asetus a; bool eloa = false;
};
// Kulman taulu: kehykset päällekkäin, nykyinen syvyys kirkkaana
class Kulma : public juce::Component, public juce::SettableTooltipClient
{
public:
    void paint (juce::Graphics&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { kert += w.deltaY; if (std::abs (kert) > .08f) { if (siirra) siirra (kert > 0 ? -1 : 1); kert = 0; } }
    int taulu = 0; double syvyys = 0, osuus = 0; std::function<void (int)> siirra; float kert = 0;
};

class WavestableEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WavestableEditor (WavestableProcessor&);
    ~WavestableEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void teema();
    void sivu (int);
    void pollNow() { timerCallback(); }
private:
    using Tila = juce::AudioProcessorValueTreeState;
    struct Nuppi { juce::Slider s; juce::Label l; std::unique_ptr<Tila::SliderAttachment> a; };
    struct Valikko { juce::ComboBox c; juce::TextButton ed, se; std::unique_ptr<Tila::ComboBoxAttachment> a; };
    void timerCallback() override;
    void nuppi (int p, const juce::String& nimi, const juce::String& ohje, int alue);
    void valikko (Valikko&, const juce::String& id, const juce::String& ohje, int alue, bool nuolet = true);
    void pane (int p, int x, int y, int koko);
    void ryhma (juce::GroupComponent&, const juce::String&, int alue, int x, int y, int w, int h);
    template <class T> void soittoon (T& c, int alue) { ws::ui::setArea (c, alue); addAndMakeVisible (c); soitto.push_back (&c); }
    WavestableProcessor& proc; WsLook look; std::map<int, std::unique_ptr<Nuppi>> nupit; std::vector<juce::Component*> soitto;
    juce::GroupComponent gAalto, gReitti, gSuodin, gLiike, gAani, gLoppu; Valikko kulmaV[4], suodin, kulku; Kulma kulma[4]; Ruutu ruutu;
    juce::ComboBox presetV, teemaV, valmisV; juce::TextButton pEd, pSe, arvo, palaa, sivut[2], piirra, tahti; std::unique_ptr<Tila::ButtonAttachment> tahtiA;
    kh::ui::EfektiPaneeli efektit; juce::MidiKeyboardComponent koskettimet; juce::TooltipWindow vihjeet { this, 500 }; int valittu = -2; bool tahdissa = true;
};
