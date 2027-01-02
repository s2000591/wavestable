#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce;

static String aika (double s) { return s < 0.9995 ? String (s < 0.01 ? String (s * 1000, 1) : String (roundToInt (s * 1000))) + " ms" : String (s, 1) + " s"; }
static String naytto (int p, float v)
{
    switch (p)
    {
        case ws::pCut:  { const double h = ws::cutoffHz (v); return h < 1000 ? String (roundToInt (h)) + " Hz" : String (h / 1000, 1) + " kHz"; }
        case ws::pMA: case ws::pA: return aika (ws::attackS (v));
        case ws::pMD: case ws::pD: return aika (ws::decayS (v));
        case ws::pR:    return aika (ws::releaseS (v));
        case ws::pTaso: return String (v, 1) + " dB";
        default:        return String (roundToInt (v * 100));
    }
}
static const char* kKulmaId[4] = { "kulma_a", "kulma_b", "kulma_c", "kulma_d" };
static AudioProcessorValueTreeState::ParameterLayout asettelu()
{
    AudioProcessorValueTreeState::ParameterLayout l; StringArray t, s, k; for (int i = 0; i < ws::Taulut::kTauluja; ++i) t.add (u8 (ws::Taulut::nimi (i))); for (int i = 0; i < ws::kSuotimet; ++i) s.add (u8 (ws::suodinNimi (i))); for (int i = 0; i < ws::kKulkuja; ++i) k.add (ws::kulkuNimi (i));
    for (int i = 0; i < 4; ++i) l.add (std::make_unique<AudioParameterChoice> (ParameterID { kKulmaId[i], 1 }, "Kulma " + String::charToString ((juce_wchar) ('A' + i)), t, i));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "kulku", 1 }, "Reitin kulku", k, 0)); l.add (std::make_unique<AudioParameterBool> (ParameterID { "tahti", 1 }, "Reitti tahdissa", true)); l.add (std::make_unique<AudioParameterChoice> (ParameterID { "suodin", 1 }, "Suodin", s, 1));
    for (int i = 0; i < ws::pCount; ++i) { const auto& q = ws::maaritykset()[(size_t) i]; l.add (std::make_unique<AudioParameterFloat> (ParameterID { q.id, 1 }, u8 (q.nimi), NormalisableRange<float> ((float) q.lo, (float) q.hi), (float) q.def, AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return naytto (i, v); }))); }
    kh::ui::lisaaEfektit (l); return l;
}

WavestableProcessor::WavestableProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), apvts (*this, nullptr, "WAVESTABLE", asettelu())
{
    for (int i = 0; i < ws::pCount; ++i) arvot[(size_t) i] = apvts.getRawParameterValue (ws::maaritykset()[(size_t) i].id);
    for (int i = 0; i < 4; ++i) kulmat[(size_t) i] = apvts.getRawParameterValue (kKulmaId[i]);
    kulku = apvts.getRawParameterValue ("kulku"); tahti = apvts.getRawParameterValue ("tahti"); suodin = apvts.getRawParameterValue ("suodin"); setCurrentProgram (0);
}
bool WavestableProcessor::isBusesLayoutSupported (const BusesLayout& l) const { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
static void nupit (ws::Asetus& a, const std::array<std::atomic<float>*, ws::pCount>& v, const std::array<std::atomic<float>*, 4>& k, const std::atomic<float>* kulku, const std::atomic<float>* tahti, const std::atomic<float>* suodin)
{
    for (size_t i = 0; i < v.size(); ++i) a.v[i] = v[i]->load(); for (size_t i = 0; i < 4; ++i) a.kulma[i] = roundToInt (k[i]->load());
    a.kulku = roundToInt (kulku->load()); a.tahti = tahti->load() > 0.5f; a.suodin = roundToInt (suodin->load());
}
ws::Asetus WavestableProcessor::asetus() const { ws::Asetus a; nupit (a, arvot, kulmat, kulku, tahti, suodin); a.reitti = reitti; return a; }
void WavestableProcessor::prepareToPlay (double fs, int)
{
    auto a = asetus(); aaniReitti = a.reitti; moottori.set (a); moottori.prepare (fs); silta.prepare (fs);
}
void WavestableProcessor::processBlock (AudioBuffer<float>& buf, MidiBuffer& midi)
{
    ScopedNoDenormals nd; const int n = buf.getNumSamples(); buf.clear(); if (n == 0) return;
    if (reittiUusi.load()) { const SpinLock::ScopedTryLockType l (lukko); if (l.isLocked()) { aaniReitti = reitti; reittiUusi = false; } }
    ws::Asetus a; nupit (a, arvot, kulmat, kulku, tahti, suodin); a.reitti = aaniReitti; moottori.set (a); silta.aseta();
    double bpm = 120, ppq = 0; bool soi = false; if (auto* ph = getPlayHead()) if (auto p = ph->getPosition()) { bpm = p->getBpm().orFallback (120.0); if (auto q = p->getPpqPosition()) { ppq = *q; soi = p->getIsPlaying(); } }
    nappaimet.processNextMidiBuffer (midi, 0, n, true); auto* L = buf.getWritePointer (0); auto* R = buf.getWritePointer (1); int done = 0;
    if (! soi) { vapaa += n * bpm / 60 / getSampleRate(); ppq = vapaa; }
    auto aja = [&] (int asti) { if (asti > done) { moottori.process (L + done, R + done, asti - done, bpm, soi, ppq + done * bpm / 60.0 / getSampleRate()); done = asti; } };
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); aja (jlimit (0, n, meta.samplePosition));
        if (m.isNoteOn()) moottori.noteOn (m.getNoteNumber(), m.getFloatVelocity()); else if (m.isNoteOff()) moottori.noteOff (m.getNoteNumber());
        else if (m.isPitchWheel()) moottori.bend ((m.getPitchWheelValue() - 8192) / 8192.0 * 2.0); else if (m.isSustainPedalOn()) moottori.sustain (true); else if (m.isSustainPedalOff()) moottori.sustain (false);
        else if (m.isController() && m.getControllerNumber() == 1) moottori.pyora (m.getControllerValue() / 127.0); else if (m.isAllNotesOff() || m.isAllSoundOff()) moottori.kaikkiPois();
    }
    aja (n);
}

void WavestableProcessor::set (const String& id, double v) { if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 ((float) v)); }
void WavestableProcessor::asetaReitti (const ws::Reitti& r)
{
    { const SpinLock::ScopedLockType l (lukko); reitti = r; } reittiUusi = true; apvts.state.setProperty ("reitti", String (ws::tekstina (r)), nullptr);
}
void WavestableProcessor::lataaReitti() { ws::Reitti r {}; ws::lueReitti (apvts.state.getProperty ("reitti", "").toString().toStdString(), r); { const SpinLock::ScopedLockType l (lukko); reitti = r; } reittiUusi = true; ohjelma = jlimit (-1, getNumPrograms() - 1, (int) apvts.state.getProperty ("ohjelma", 0)); ryhma_ = jlimit (0, (int) ws::rCount - 1, (int) apvts.state.getProperty ("ryhma", 0)); }
void WavestableProcessor::aseta (const ws::Soundi& s)
{
    for (int i = 0; i < 4; ++i) set (kKulmaId[i], s.a.kulma[(size_t) i]); set ("kulku", s.a.kulku); set ("tahti", s.a.tahti ? 1 : 0); set ("suodin", s.a.suodin);
    for (int i = 0; i < ws::pCount; ++i) set (ws::maaritykset()[(size_t) i].id, s.a.v[(size_t) i]); asetaReitti (s.a.reitti); kh::ui::asetaEfektit (apvts, s.fx);
}
void WavestableProcessor::talleta() { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); t.setProperty ("ryhma", ryhma_, nullptr); historia.push_back (t); if (historia.size() > 50) historia.erase (historia.begin()); }
bool WavestableProcessor::palaa() { if (historia.empty()) return false; auto t = historia.back(); historia.pop_back(); apvts.replaceState (t.createCopy()); lataaReitti(); return true; }
void WavestableProcessor::setCurrentProgram (int i) { ohjelma = jlimit (0, getNumPrograms() - 1, i); ryhma_ = ws::presetit()[(size_t) ohjelma].ryhma; aseta (ws::preset (ohjelma)); }
void WavestableProcessor::valitse (int i) { talleta(); setCurrentProgram (i); }
void WavestableProcessor::arvo() { talleta(); aseta (ws::arvo (ryhma_, (uint32_t) Random::getSystemRandom().nextInt (0x7ffffff) + 1)); ohjelma = -1; }
void WavestableProcessor::getStateInformation (MemoryBlock& d) { auto t = apvts.copyState(); t.setProperty ("ohjelma", ohjelma, nullptr); t.setProperty ("ryhma", ryhma_, nullptr); if (auto x = t.createXml()) copyXmlToBinary (*x, d); }
void WavestableProcessor::setStateInformation (const void* d, int n)
{
    if (auto x = getXmlFromBinary (d, n)) if (x->hasTagName (apvts.state.getType())) { apvts.replaceState (ValueTree::fromXml (*x)); lataaReitti(); historia.clear(); }
}
AudioProcessorEditor* WavestableProcessor::createEditor() { return new WavestableEditor (*this); }
#ifndef WS_NO_PLUGIN_ENTRY
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new WavestableProcessor(); }
#endif
