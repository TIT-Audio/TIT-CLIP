#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "TitClipCore.h"

class TitClipProcessor : public juce::AudioProcessor
{
public:
    TitClipProcessor();
    void prepareToPlay (double sr, int block) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainOutputChannelSet() == l.getMainInputChannelSet() && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono()); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "TIT CLIP"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    titclip::Params currentParams() const;
    // presets de usuario (archivos .xml en la carpeta de datos del usuario) y preset de arranque
    static juce::File presetDir(); static juce::StringArray listPresets();
    bool savePreset (const juce::String& name); bool loadPreset (const juce::String& name); static bool deletePreset (const juce::String& name);
    static juce::String startupName(); static void setStartupName (const juce::String& n);
    // medidores: pico de entrada y de salida, y cuanto recorta (dB) el ultimo bloque
    std::atomic<float> inPeak { 0.f }, outPeak { 0.f }, clipDb { 0.f };
private:
    titclip::Clipper clipper;
    std::unique_ptr<juce::dsp::Oversampling<float>> os[4];
    int maxBlock = 512, curOs = -1; double fs = 48000.0, agInPow = 0.0, agOutPow = 0.0, agDb = 0.0; float lastAg = 1.f, lastGin = 1.f;
};
