#pragma once
#include "PluginProcessor.h"

// mismo aspecto que el resto de plugins TIT: potenciometros con anillo rosa sobre cuerpo oscuro
class TitClipLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
        const float d = juce::jmin (b.getWidth(), b.getHeight()); b = b.withSizeKeepingCentre (d, d);
        const float cx = b.getCentreX(), cy = b.getCentreY(), r = d * 0.5f, th = juce::jmax (5.f, d * 0.09f), ar = r - th * 0.5f, ang = a0 + pos * (a1 - a0);
        juce::Path track; track.addCentredArc (cx, cy, ar, ar, 0.f, a0, a1, true);
        g.setColour (juce::Colour (0xff2c2c38)); g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path val; val.addCentredArc (cx, cy, ar, ar, 0.f, a0, ang, true);
        g.setColour (juce::Colour (0xffff2fb0)); g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const float br = ar - th - 3.f;
        g.setColour (juce::Colour (0xf0101016)); g.fillEllipse (cx - br, cy - br, br * 2.f, br * 2.f);
        g.setColour (juce::Colour (0x55ffffff)); g.drawEllipse (cx - br, cy - br, br * 2.f, br * 2.f, 1.2f);
        juce::Path p; p.addRoundedRectangle (-2.f, -br + 3.f, 4.f, br * 0.5f, 2.f);
        g.setColour (juce::Colours::white); g.fillPath (p, juce::AffineTransform::rotation (ang).translated (cx, cy));
    }
};

class TitClipEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TitClipEditor (TitClipProcessor&);
    ~TitClipEditor() override { setLookAndFeel (nullptr); }
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    // el contenido vive en un diseño fijo de 760x460 que se escala entero al redimensionar;
    // el fondo se dibuja aparte, cubriendo toda la ventana, asi que ni se mueve ni se deforma
    struct Content : juce::Component { std::function<void (juce::Graphics&)> onPaint; void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); } } content;
    void paintContent (juce::Graphics&);
    void timerCallback() override;
    struct Knob { juce::Slider s; juce::Label l; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> a; };
    void addKnob (Knob&, const char* id, const char* text, const char* suffix, int decimals);
        void refreshMode();
    juce::TextButton bPreset { "Preset" }; juce::String presetName; void showPresetMenu();
    TitClipProcessor& proc; TitClipLook laf; juce::Image bg;
    Knob gin, thr, out, sat, ceilK;
    juce::TextButton bAnalog { "ANALOG" }, bDigital { "DIGITAL" };
    juce::ComboBox cbOs, cbType; juce::Label lOs, lType;
    juce::ToggleButton ceilOn { "Ceiling" }, autoGain { "Autogain" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osA, typeA;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ceilA, agA;
    juce::Rectangle<int> curveArea, meterArea, panelMain, panelOpt;
    titclip::Clipper curveClip; int shownMode = -1;
    // colores de las barras (se guardan en un archivo de la carpeta de datos y se cargan al arrancar)
    juce::Colour colIO { 0xffff2fb0 }, colGR { 0xff4a58d0 }, colCurve { 0xffffffff }; bool ioCustom = false, grCustom = false, curveCustom = false;
    static juce::File viewFile(); void loadView(); void saveView();
    float inShown = -60.f, outShown = -60.f, grShown = 0.f;
};
