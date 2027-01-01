#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "Presetit.h"
#include "ui/EfektiPaneeli.h"

inline juce::String u8 (const char* s) { return juce::String::fromUTF8 (s); }

class WavestableProcessor : public juce::AudioProcessor
{
public:
    WavestableProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Wavestable"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }
    int getNumPrograms() override { return (int) ws::presetit().size(); }
    int getCurrentProgram() override { return ohjelma < 0 ? 0 : ohjelma; }
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int i) override { return u8 (ws::presetit()[(size_t) juce::jlimit (0, getNumPrograms() - 1, i)].nimi); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // viestisäie
    ws::Asetus asetus() const;
    int valittu() const { return ohjelma; }       // -1 = arvottu
    int ryhma() const { return ryhma_; }
    void valitse (int);                           // PALAA muistaa edellisen
    void arvo();                                  // uusi soundi samasta ryhmästä
    bool palaa();
    bool voiPalata() const { return ! historia.empty(); }
    void talleta();
    void asetaReitti (const ws::Reitti&);         // suhteessa pisteeseen
    void set (const juce::String& id, double v);

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState nappaimet;
    ws::Moottori moottori;                        // käyttöliittymä lukee vain nakyman
    kh::ui::EfektiSilta silta { apvts, &moottori.fx };

private:
    void aseta (const ws::Soundi&);
    void lataaReitti();
    std::array<std::atomic<float>*, ws::pCount> arvot {}; std::array<std::atomic<float>*, 4> kulmat {}; std::atomic<float>*kulku = nullptr, *tahti = nullptr, *suodin = nullptr;
    ws::Reitti reitti {}, aaniReitti {}; mutable juce::SpinLock lukko; std::atomic<bool> reittiUusi { false };
    std::vector<juce::ValueTree> historia; int ohjelma = 0, ryhma_ = 0; double vapaa = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WavestableProcessor)
};
