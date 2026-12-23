#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout TitClipProcessor::layout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Mode", StringArray { "Analog", "Digital" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "gin", 1 }, "Input", NormalisableRange<float> (-20.f, 20.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "inDb", 1 }, "Drive / Gain", NormalisableRange<float> (-12.f, 24.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "thrDb", 1 }, "Threshold / Clip level", NormalisableRange<float> (-32.f, 0.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "outDb", 1 }, "Output", NormalisableRange<float> (-12.f, 12.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "os", 1 }, "Oversampling", StringArray { "Off", "2x", "4x", "8x", "16x" }, 2));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "type", 1 }, "Clip type", StringArray { "Hard", "Normal", "Pro" }, 1));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "sat", 1 }, "Saturator", NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "ceilOn", 1 }, "Ceiling on", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "autogain", 1 }, "Autogain", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "ceilDb", 1 }, "Ceiling", NormalisableRange<float> (-24.f, 0.f, 0.1f), 0.f));
    return { p.begin(), p.end() };
}

TitClipProcessor::TitClipProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true).withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TITCLIP", layout())
{
    for (int i = 0; i < 4; ++i) os[i] = std::make_unique<juce::dsp::Oversampling<float>> (2, (size_t) (i + 1), juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, false);
    const auto sp = startupName(); if (sp.isNotEmpty()) loadPreset (sp);   // un proyecto guardado restaura su propio estado despues y manda sobre esto
}

titclip::Params TitClipProcessor::currentParams() const
{
    auto g = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    titclip::Params p; p.mode = (int) g ("mode"); p.inDb = g ("inDb"); p.thrDb = g ("thrDb"); p.outDb = g ("outDb"); p.type = (int) g ("type"); p.saturator = g ("sat");
    p.ceilOn = g ("ceilOn") > 0.5f; p.ceilDb = g ("ceilDb"); return p;
}

void TitClipProcessor::prepareToPlay (double sr, int block)
{
    fs = sr; agInPow = agOutPow = 0.0; agDb = 0.0; lastAg = 1.f; lastGin = 1.f;
    maxBlock = juce::jmax (64, block); curOs = -1;
    for (auto& o : os) { o->reset(); o->initProcessing ((size_t) maxBlock); }
}

void TitClipProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    const int n = b.getNumSamples(), nc = juce::jmin (2, b.getNumChannels()); if (nc < 1 || n < 1) return;
    clipper.update (currentParams());
    const int idx = (int) apvts.getRawParameterValue ("os")->load();   // 0 = sin sobremuestreo, 1..4 = 2x..16x
    if (idx != curOs) { curOs = idx; if (idx > 0) os[idx - 1]->reset(); setLatencySamples (idx > 0 ? juce::roundToInt (os[idx - 1]->getLatencyInSamples()) : 0); }
    double pre = 0.0; for (int c = 0; c < nc; ++c) { const double r = (double) b.getRMSLevel (c, 0, n); pre += r * r; } pre /= nc;   // el Autogain escucha ANTES de Drive/Input
    {   // Input general (entra a todo el plugin: medidor IN, Drive y recorte). El Autogain escucha antes, asi que no lo anula
        const float gi = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("gin")->load());
        if (std::abs (gi - 1.f) > 1.0e-6f || std::abs (lastGin - 1.f) > 1.0e-6f) b.applyGainRamp (0, n, lastGin, gi);
        lastGin = gi;
    }
    inPeak = b.getMagnitude (0, n);
    float grMax = 1.f;
    for (int start = 0; start < n; start += maxBlock)
    {
        const int len = juce::jmin (maxBlock, n - start);
        juce::dsp::AudioBlock<float> blk (b.getArrayOfWritePointers(), (size_t) nc, (size_t) start, (size_t) len);
        if (idx == 0) { for (int c = 0; c < nc; ++c) { float* d = blk.getChannelPointer ((size_t) c); for (int i = 0; i < len; ++i) d[i] = clipper.process (d[i], grMax); } }
        else
        {
            auto up = os[idx - 1]->processSamplesUp (blk);
            for (size_t c = 0; c < up.getNumChannels(); ++c) { float* d = up.getChannelPointer (c); for (size_t i = 0; i < up.getNumSamples(); ++i) d[i] = clipper.process (d[i], grMax); }
            os[idx - 1]->processSamplesDown (blk);
        }
    }
    const float o = b.getMagnitude (0, n); outPeak = o;
    const auto pp = currentParams();
    clipDb = titclip::linToDb (grMax);   // medido muestra a muestra dentro de la curva, sin desfase por la latencia del sobremuestreo
    {   // Autogain: lleva la potencia de salida (sin contar la ruleta Output) a la de entrada, medidas en ~2 s; apagado = ganancia 1
        double post = 0.0; for (int c = 0; c < nc; ++c) { const double r = (double) b.getRMSLevel (c, 0, n); post += r * r; } post /= nc;
        const double og = (double) titclip::dbToLin (pp.outDb); post /= (og * og);
        const double a2 = std::exp (-(double) n / (fs * 2.0));
        agInPow = a2 * agInPow + (1.0 - a2) * pre; agOutPow = a2 * agOutPow + (1.0 - a2) * post;
        const bool on = apvts.getRawParameterValue ("autogain")->load() > 0.5f;
        const double target = (on && agInPow > 1.0e-8 && agOutPow > 1.0e-10) ? std::clamp (10.0 * std::log10 (agInPow / agOutPow), -24.0, 24.0) : 0.0;
        agDb += (target - agDb) * (1.0 - std::exp (-(double) n / (fs * 0.3)));
        if (! on && std::abs (agDb) < 0.01) agDb = 0.0;
        const float g1 = juce::Decibels::decibelsToGain ((float) agDb);
        if (std::abs (g1 - lastAg) > 1.0e-6f || std::abs (g1 - 1.f) > 1.0e-6f) b.applyGainRamp (0, n, lastAg, g1);
        lastAg = g1;
    }
    outPeak = b.getMagnitude (0, n);   // el medidor OUT muestra lo que sale de verdad (con Autogain y Output)
}

juce::AudioProcessorEditor* TitClipProcessor::createEditor() { return new TitClipEditor (*this); }
void TitClipProcessor::getStateInformation (juce::MemoryBlock& d) { if (auto x = apvts.copyState().createXml()) copyXmlToBinary (*x, d); }
void TitClipProcessor::setStateInformation (const void* d, int s) { if (auto x = getXmlFromBinary (d, s)) apvts.replaceState (juce::ValueTree::fromXml (*x)); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new TitClipProcessor(); }

// ---- presets ----
juce::File TitClipProcessor::presetDir()
{ auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("TIT Audio").getChildFile ("TITCLIP presets"); d.createDirectory(); return d; }
juce::StringArray TitClipProcessor::listPresets()
{ juce::StringArray r; for (auto& f : presetDir().findChildFiles (juce::File::findFiles, false, "*.xml")) r.add (f.getFileNameWithoutExtension()); r.sort (true); return r; }
bool TitClipProcessor::savePreset (const juce::String& name)
{
    const auto nm = juce::File::createLegalFileName (name.trim()); if (nm.isEmpty()) return false;
    auto x = apvts.copyState().createXml(); if (x == nullptr) return false;
    return presetDir().getChildFile (nm + ".xml").replaceWithText (x->toString());
}
bool TitClipProcessor::loadPreset (const juce::String& name)
{
    auto f = presetDir().getChildFile (juce::File::createLegalFileName (name) + ".xml"); if (! f.existsAsFile()) return false;
    if (auto x = juce::XmlDocument::parse (f)) { if (! x->hasTagName (apvts.state.getType())) return false; apvts.replaceState (juce::ValueTree::fromXml (*x)); return true; }
    return false;
}
bool TitClipProcessor::deletePreset (const juce::String& name) { return presetDir().getChildFile (juce::File::createLegalFileName (name) + ".xml").deleteFile(); }
juce::String TitClipProcessor::startupName()
{ auto f = presetDir().getSiblingFile ("TITCLIP.startup"); return f.existsAsFile() ? f.loadFileAsString().trim() : juce::String(); }
void TitClipProcessor::setStartupName (const juce::String& n)
{ auto f = presetDir().getSiblingFile ("TITCLIP.startup"); if (n.isEmpty()) f.deleteFile(); else f.replaceWithText (n); }
