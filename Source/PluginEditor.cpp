#include "PluginEditor.h"
#include "BinaryData.h"

static const juce::Colour kPink (0xffff2fb0), kPink2 (0xffff7ac0);

juce::File TitClipEditor::viewFile() { return TitClipProcessor::presetDir().getSiblingFile ("TITCLIP.view"); }
void TitClipEditor::loadView()
{
    const auto f = viewFile(); if (! f.existsAsFile()) return;
    for (auto& ln : juce::StringArray::fromLines (f.loadFileAsString()))
    {
        const auto k = ln.upToFirstOccurrenceOf ("=", false, false).trim(), v = ln.fromFirstOccurrenceOf ("=", false, false).trim();
        if (v.isEmpty()) continue;
        if (k == "inout") { colIO = juce::Colour ((juce::uint32) v.getHexValue32()); ioCustom = true; }
        if (k == "curve") { colCurve = juce::Colour ((juce::uint32) v.getHexValue32()); curveCustom = true; }
        if (k == "gr")    { colGR = juce::Colour ((juce::uint32) v.getHexValue32()); grCustom = true; }
    }
}
void TitClipEditor::saveView()
{
    juce::String t; if (ioCustom) t << "inout=" << juce::String::toHexString ((int) colIO.getARGB()) << "\n"; if (grCustom) t << "gr=" << juce::String::toHexString ((int) colGR.getARGB()) << "\n"; if (curveCustom) t << "curve=" << juce::String::toHexString ((int) colCurve.getARGB()) << "\n";
    if (t.isEmpty()) viewFile().deleteFile(); else viewFile().replaceWithText (t);
}

namespace
{
struct ColourBox : public juce::Component, private juce::ChangeListener
{
    ColourBox (juce::Colour c, std::function<void (juce::Colour)> cb) : sel (juce::ColourSelector::showColourspace | juce::ColourSelector::showSliders, 4, 4), onPick (std::move (cb))
    { sel.setCurrentColour (c, juce::dontSendNotification); sel.addChangeListener (this); addAndMakeVisible (sel); setSize (260, 280); }
    ~ColourBox() override { sel.removeChangeListener (this); }
    void resized() override { sel.setBounds (getLocalBounds()); }
    void changeListenerCallback (juce::ChangeBroadcaster*) override { onPick (sel.getCurrentColour().withAlpha ((juce::uint8) 255)); }
    juce::ColourSelector sel; std::function<void (juce::Colour)> onPick;
};
const juce::uint32 kBarCols[8] = { 0xffff2fb0, 0xff3aa0ff, 0xff39d98a, 0xffffd23f, 0xffff8c42, 0xffff4d4d, 0xffa678ff, 0xffffffff };
const juce::uint32 kCurveCols[8] = { 0xffffffff, 0xffff2fb0, 0xff3aa0ff, 0xff39d98a, 0xffffd23f, 0xffff8c42, 0xffff4d4d, 0xffa678ff };
const char* const kCurveNames[8] = { "Default (white)", "Pink", "Blue", "Green", "Yellow", "Orange", "Red", "Violet" };
const char* const kBarNames[8] = { "Default", "Blue", "Green", "Yellow", "Orange", "Red", "Violet", "White" };
}

void TitClipEditor::addKnob (Knob& k, const char* id, const char* text, const char* suffix, int decimals)
{
    k.s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
    k.s.setRotaryParameters (juce::degreesToRadians (225.f), juce::degreesToRadians (495.f), true);
    k.s.setTextValueSuffix (suffix); k.s.setNumDecimalPlacesToDisplay (decimals);
    k.s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white); k.s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xcc101016));
    k.s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0x55ffffff));
    k.s.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue()));
    k.l.setText (text, juce::dontSendNotification); k.l.setJustificationType (juce::Justification::centred); k.l.setFont (juce::FontOptions (13.f, juce::Font::bold)); k.l.setColour (juce::Label::textColourId, juce::Colours::white);
    content.addAndMakeVisible (k.s); content.addAndMakeVisible (k.l);
    k.a = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.s);
}

TitClipEditor::TitClipEditor (TitClipProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&laf);
    addAndMakeVisible (content); content.onPaint = [this] (juce::Graphics& g) { paintContent (g); };
    bg = juce::ImageCache::getFromMemory (BinaryData::bg_v1_jpg, BinaryData::bg_v1_jpgSize);
    addKnob (gin, "gin", "IN", " dB", 1); addKnob (thr, "thrDb", "THRESHOLD", " dB", 1); addKnob (out, "outDb", "OUTPUT", " dB", 1);
    addKnob (sat, "sat", "SATURATOR", " %", 0); addKnob (ceilK, "ceilDb", "CEILING", " dB", 1);
    ceilK.s.setSliderStyle (juce::Slider::LinearHorizontal); ceilK.s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18); ceilK.s.setColour (juce::Slider::trackColourId, kPink); ceilK.s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    auto modeBtn = [this] (juce::TextButton& b, int m)
    {
        b.setClickingTogglesState (false); b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xcc101016)); b.setColour (juce::TextButton::buttonOnColourId, kPink);
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::white); b.setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        b.onClick = [this, m] { if (auto* pr = proc.apvts.getParameter ("mode")) { pr->beginChangeGesture(); pr->setValueNotifyingHost (pr->convertTo0to1 ((float) m)); pr->endChangeGesture(); } };
        content.addAndMakeVisible (b);
    };
    modeBtn (bAnalog, 0); modeBtn (bDigital, 1);
    cbOs.addItemList ({ "Off", "2x", "4x", "8x", "16x" }, 1); cbType.addItemList ({ "Hard", "Normal", "Pro" }, 1);
    for (auto* c : { &cbOs, &cbType }) { c->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xcc101016)); c->setColour (juce::ComboBox::textColourId, juce::Colours::white); c->setColour (juce::ComboBox::outlineColourId, juce::Colour (0x55ffffff)); c->setColour (juce::ComboBox::arrowColourId, kPink); content.addAndMakeVisible (*c); }
    lOs.setText ("OVERSAMPLING", juce::dontSendNotification); lType.setText ("CLIP TYPE", juce::dontSendNotification);
    for (auto* l : { &lOs, &lType }) { l->setFont (juce::FontOptions (12.f, juce::Font::bold)); l->setColour (juce::Label::textColourId, juce::Colours::white); content.addAndMakeVisible (*l); }
    osA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "os", cbOs);
    typeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "type", cbType);
    ceilOn.setColour (juce::ToggleButton::textColourId, juce::Colours::white); ceilOn.setColour (juce::ToggleButton::tickColourId, kPink); content.addAndMakeVisible (ceilOn);
    ceilA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "ceilOn", ceilOn);
    autoGain.setColour (juce::ToggleButton::textColourId, juce::Colours::white); autoGain.setColour (juce::ToggleButton::tickColourId, kPink); content.addAndMakeVisible (autoGain);
    autoGain.setTooltip ("Autogain: matches the output level to the input level (listens before Drive/Input; the Output knob stays on top)");
    agA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "autogain", autoGain);
    content.addAndMakeVisible (bPreset); bPreset.onClick = [this] { showPresetMenu(); };
    setResizeLimits (608, 368, 1520, 920); setResizable (true, true); if (auto* c = getConstrainer()) c->setFixedAspectRatio (760.0 / 460.0);
    loadView(); setSize (760, 460); refreshMode(); ceilK.s.setVisible (shownMode == 1 && proc.apvts.getRawParameterValue ("ceilOn")->load() > 0.5f); startTimerHz (30);
}

void TitClipEditor::refreshMode()
{
    const int m = (int) proc.apvts.getRawParameterValue ("mode")->load();
    if (m == shownMode) return;
    shownMode = m; const bool dig = m == 1;
    bAnalog.setToggleState (! dig, juce::dontSendNotification); bDigital.setToggleState (dig, juce::dontSendNotification);
    thr.l.setText (dig ? "CLIP LEVEL" : "THRESHOLD", juce::dontSendNotification);
    for (auto* c : { (juce::Component*) &sat.s, (juce::Component*) &sat.l, (juce::Component*) &ceilK.s, (juce::Component*) &ceilK.l, (juce::Component*) &cbType, (juce::Component*) &lType, (juce::Component*) &ceilOn })
        c->setEnabled (dig), c->setAlpha (dig ? 1.f : 0.35f);
    content.repaint();
}

void TitClipEditor::timerCallback() { refreshMode(); { const bool show = shownMode == 1 && proc.apvts.getRawParameterValue ("ceilOn")->load() > 0.5f; if (ceilK.s.isVisible() != show) ceilK.s.setVisible (show); } content.repaint (curveArea.getUnion (meterArea).expanded (6)); }

void TitClipEditor::showPresetMenu()
{
    juce::PopupMenu m; const juce::StringArray names = TitClipProcessor::listPresets(); const juce::String sp = TitClipProcessor::startupName();
    m.addItem (1, "Save as...");
    m.addSeparator();
    for (int i = 0; i < names.size(); ++i) m.addItem (100 + i, names[i], true, names[i] == presetName);
    juce::PopupMenu del, st;
    for (int i = 0; i < names.size(); ++i) { del.addItem (300 + i, names[i]); st.addItem (500 + i, names[i], true, names[i] == sp); }
    st.addSeparator(); st.addItem (2, "Factory settings", true, sp.isEmpty());
    m.addSeparator(); m.addSubMenu ("Delete", del, names.size() > 0); m.addSubMenu ("Start with", st);
    {   juce::PopupMenu cm, io, gr;
        for (int i = 0; i < 8; ++i)
        {
            const juce::String nm = i == 0 ? "Default (pink)" : kBarNames[i]; const juce::String nm2 = i == 0 ? "Default (indigo)" : kBarNames[i];
            io.addColouredItem (700 + i, nm, juce::Colour (kBarCols[i]), true, i == 0 ? ! ioCustom : (ioCustom && colIO.getARGB() == juce::Colour (kBarCols[i]).getARGB()));
            gr.addColouredItem (720 + i, nm2, i == 0 ? juce::Colour (0xff4a58d0) : juce::Colour (kBarCols[i]), true, i == 0 ? ! grCustom : (grCustom && colGR.getARGB() == juce::Colour (kBarCols[i]).getARGB()));
        }
        io.addItem (708, "Other colour..."); gr.addItem (728, "Other colour...");
        juce::PopupMenu cv;
        for (int i = 0; i < 8; ++i) cv.addColouredItem (740 + i, kCurveNames[i], juce::Colour (kCurveCols[i]), true, i == 0 ? ! curveCustom : (curveCustom && colCurve.getARGB() == juce::Colour (kCurveCols[i]).getARGB()));
        cv.addItem (748, "Other colour...");
        cm.addSubMenu ("IN / OUT bars", io); cm.addSubMenu ("GR bar", gr); cm.addSubMenu ("Curve line (knee)", cv); m.addSeparator(); m.addSubMenu ("Colours", cm); }
    juce::Component::SafePointer<TitClipEditor> sf (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bPreset), [sf, names] (int r)
    {
        if (sf == nullptr || r == 0) return;
        auto refresh = [sf] { sf->bPreset.setButtonText (sf->presetName.isNotEmpty() ? sf->presetName : "Preset"); sf->resized(); };
        if (r >= 740 && r < 750)
        {
            const int k = r - 740;
            if (k == 8) { juce::CallOutBox::launchAsynchronously (std::make_unique<ColourBox> (sf->colCurve, [sf] (juce::Colour c) { if (sf == nullptr) return; sf->colCurve = c; sf->curveCustom = true; sf->saveView(); sf->content.repaint(); }), sf->bPreset.getScreenBounds(), nullptr); return; }
            sf->curveCustom = k != 0; sf->colCurve = juce::Colour (kCurveCols[k]); sf->saveView(); sf->content.repaint(); return;
        }
        if (r >= 700 && r < 740)
        {
            const bool io = r < 720; const int k = r - (io ? 700 : 720);
            auto& col = io ? sf->colIO : sf->colGR; auto& cu = io ? sf->ioCustom : sf->grCustom;
            if (k == 8) { juce::CallOutBox::launchAsynchronously (std::make_unique<ColourBox> (col, [sf, io] (juce::Colour c) { if (sf == nullptr) return; (io ? sf->colIO : sf->colGR) = c; (io ? sf->ioCustom : sf->grCustom) = true; sf->saveView(); sf->content.repaint(); }), sf->bPreset.getScreenBounds(), nullptr); return; }
            cu = k != 0; col = k == 0 ? (io ? juce::Colour (0xffff2fb0) : juce::Colour (0xff4a58d0)) : juce::Colour (kBarCols[k]); sf->saveView(); sf->content.repaint(); return;
        }
        if (r == 1)
        {
            auto* w = new juce::AlertWindow ("Save preset", "Name:", juce::MessageBoxIconType::NoIcon);
            w->addTextEditor ("n", sf->presetName); w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
            w->enterModalState (true, juce::ModalCallbackFunction::create ([sf, w] (int res)
            { if (res == 1 && sf != nullptr) { auto n = w->getTextEditorContents ("n").trim(); if (sf->proc.savePreset (n)) { sf->presetName = n; sf->bPreset.setButtonText (n); sf->resized(); } } }), true);
        }
        else if (r >= 100 && r < 300) { if (sf->proc.loadPreset (names[r - 100])) { sf->presetName = names[r - 100]; refresh(); } }
        else if (r >= 300 && r < 500) { TitClipProcessor::deletePreset (names[r - 300]); if (sf->presetName == names[r - 300]) { sf->presetName = {}; refresh(); } if (TitClipProcessor::startupName() == names[r - 300]) TitClipProcessor::setStartupName ({}); }
        else if (r >= 500) TitClipProcessor::setStartupName (names[r - 500]);
        else if (r == 2) TitClipProcessor::setStartupName ({});
    });
}

void TitClipEditor::resized()
{
    const double sc = juce::jmin (getWidth() / 760.0, getHeight() / 460.0);
    content.setBounds (0, 0, 760, 460); content.setTransform (juce::AffineTransform::scale ((float) sc));
    const juce::Rectangle<int> design (0, 0, 760, 460);
    { const int pw = juce::jlimit (70, 170, juce::GlyphArrangement::getStringWidthInt (juce::Font (juce::FontOptions (13.f)), bPreset.getButtonText()) + 24); bPreset.setBounds (760 - 12 - pw, 14, pw, 26); }
    auto r = design.reduced (12); r.removeFromTop (44);
    meterArea = r.removeFromTop (110);
    r.removeFromTop (8);
    auto mid = r.removeFromTop (180);
    curveArea = mid.removeFromLeft (250); mid.removeFromLeft (8);
    r.removeFromTop (8);
    panelMain = mid; panelOpt = r;
    auto place = [] (Knob& k, juce::Rectangle<int> b) { k.l.setBounds (b.removeFromTop (18)); k.s.setBounds (b); };
    auto m = panelMain.reduced (10, 6); m.removeFromTop (18); const int w = m.getWidth() / 4;
    place (gin, m.removeFromLeft (w)); place (thr, m.removeFromLeft (w)); place (sat, m.removeFromLeft (w)); place (out, m);
    auto o = panelOpt.reduced (14, 6); o.removeFromTop (18);
    auto modes = o.removeFromLeft (110); bAnalog.setBounds (modes.removeFromTop (modes.getHeight() / 2).reduced (0, 4)); bDigital.setBounds (modes.reduced (0, 4));
    o.removeFromLeft (10);
    auto c1 = o.removeFromLeft (110); lOs.setBounds (c1.removeFromTop (16)); cbOs.setBounds (c1.removeFromTop (28)); 
    o.removeFromLeft (10);
    auto c2 = o.removeFromLeft (150); lType.setBounds (c2.removeFromTop (16)); cbType.setBounds (c2.removeFromTop (28));
    o.removeFromLeft (10);
    autoGain.setBounds (o.removeFromLeft (100).removeFromTop (24).translated (0, 16)); o.removeFromLeft (10);
    ceilOn.setBounds (o.removeFromTop (24)); ceilK.l.setBounds ({}); ceilK.s.setBounds (o.removeFromTop (28).withTrimmedRight (0));
}

void TitClipEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);
    if (bg.isValid())
    {   // la imagen cubre toda la ventana sin deformarse (se recorta lo que sobra, centrado), igual que en los otros plugins
        const int W = getWidth(), H = getHeight(), iw = bg.getWidth(), ih = bg.getHeight();
        const double sc = juce::jmax ((double) W / iw, (double) H / ih); const int sw = juce::jmin (iw, (int) std::ceil (W / sc)), sh = juce::jmin (ih, (int) std::ceil (H / sc));
        g.drawImage (bg, 0, 0, W, H, (iw - sw) / 2, (ih - sh) / 2, sw, sh);
    }
}

void TitClipEditor::paintContent (juce::Graphics& g)
{
    auto box = [&] (juce::Rectangle<int> r, const char* title, juce::Colour tc = kPink)
    {
        g.setColour (juce::Colour (0x22000000)); g.fillRoundedRectangle (r.toFloat(), 10.f);
        g.setColour (juce::Colour (0x55ffffff)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.f, 1.f);
        g.setColour (tc); g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.drawText (title, r.getX() + 14, r.getY() + 4, r.getWidth() - 28, 16, juce::Justification::centredLeft);
    };
    g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (24.f, juce::Font::bold)); g.drawText ("TIT CLIP", 28, 10, 200, 32, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.7f)); g.setFont (juce::FontOptions (13.f)); g.drawText ("Clipper", 140, 14, 200, 32, juce::Justification::centredLeft);
    box (panelMain, "CLIP"); box (panelOpt, "MODE", juce::Colours::white);
    {   // medidor horizontal como el de TIT COMP: IN, GR y OUT del mismo tamaño; la GR en añil porque es un clipper
        const float in = juce::Decibels::gainToDecibels (proc.inPeak.load(), -60.f), out = juce::Decibels::gainToDecibels (proc.outPeak.load(), -60.f), gr = proc.clipDb.load();
        inShown += (in > inShown ? 0.6f : 0.08f) * (in - inShown); outShown += (out > outShown ? 0.6f : 0.08f) * (out - outShown); grShown += (gr > grShown ? 0.5f : 0.12f) * (gr - grShown);
        const auto m = meterArea.toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.32f)); g.fillRoundedRectangle (m, 10.f);
        g.setColour (kPink.withAlpha (0.6f)); g.drawRoundedRectangle (m.reduced (0.5f), 10.f, 1.2f);
        struct Bar { const char* name; float v, lo, hi; bool isGr; };
        const Bar bars[3] = { { "IN", inShown, -60.f, 0.f, false }, { "GR", grShown, 0.f, 20.f, true }, { "OUT", outShown, -60.f, 0.f, false } };
        const float rowH = 30.f, gap = 3.f;
        for (int i = 0; i < 3; ++i)
        {
            const auto& b = bars[i]; const float y = m.getY() + 4.f + (float) i * (rowH + gap);
            const juce::Rectangle<float> r (m.getX() + 46.f, y, m.getWidth() - 46.f - 88.f, rowH);
            g.setFont (juce::Font (juce::FontOptions (15.f, juce::Font::bold))); g.setColour (juce::Colours::white);
            g.drawText (b.name, (int) (m.getX() + 10.f), (int) y, 40, (int) rowH, juce::Justification::centredLeft);
            g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (r, 4.f);
            const float frac = juce::jlimit (0.f, 1.f, (b.v - b.lo) / (b.hi - b.lo));
            const auto fr = r.withWidth (juce::jmax (0.f, r.getWidth() * frac));
            if (b.isGr) g.setGradientFill (juce::ColourGradient (grCustom ? colGR.darker (0.5f) : juce::Colour (0xff1f2470), r.getX(), 0.f, colGR, r.getRight(), 0.f, false));   // añil por defecto
            else        g.setGradientFill (juce::ColourGradient (colIO, r.getX(), 0.f, ioCustom ? colIO.brighter (0.4f) : kPink2, r.getRight(), 0.f, false));
            g.fillRoundedRectangle (fr, 4.f);
            g.setColour (kPink2.withAlpha (0.8f)); g.drawRoundedRectangle (r, 4.f, 1.f);
            g.setFont (9.f);
            const float marks[] = { 0.f, 2.f, 4.f, 6.f, 8.f, 10.f, 12.f, 14.f, 16.f, 18.f, 20.f }, marksDb[] = { -60.f, -48.f, -36.f, -24.f, -18.f, -12.f, -6.f, -3.f, 0.f };
            for (int k = 0; k < (b.isGr ? 11 : 9); ++k)
            {
                const float v = b.isGr ? marks[k] : marksDb[k], x = r.getX() + r.getWidth() * (v - b.lo) / (b.hi - b.lo);
                g.setColour (juce::Colours::white.withAlpha (0.28f)); g.drawVerticalLine ((int) x, r.getY() + 2.f, r.getBottom() - 2.f);
                g.setColour (juce::Colours::white.withAlpha (0.75f)); g.drawText (juce::String ((int) v), (int) (x - 14.f), (int) (r.getBottom() - 11.f), 28, 10, juce::Justification::centred);
            }
            g.setFont (juce::Font (juce::FontOptions (14.f, juce::Font::bold))); g.setColour (juce::Colours::white);
            g.drawText (juce::String (b.v, 1) + " dB", (int) (r.getRight() + 6.f), (int) y, 78, (int) rowH, juce::Justification::centredRight);
        }
    }
    // curva de transferencia con los ajustes actuales (eje x: entrada -48..+12 dBFS, eje y: salida)
    g.setColour (juce::Colour (0x40000000)); g.fillRoundedRectangle (curveArea.toFloat(), 8.f);
    g.setColour (juce::Colour (0x55ffffff)); g.drawRoundedRectangle (curveArea.toFloat().reduced (0.5f), 8.f, 1.f);
    const auto a = curveArea.toFloat().reduced (14.f, 12.f);
    auto X = [&] (float db) { return a.getX() + (db + 48.f) / 60.f * a.getWidth(); };
    auto Y = [&] (float db) { return a.getBottom() - (juce::jlimit (-48.f, 12.f, db) + 48.f) / 60.f * a.getHeight(); };
    g.setColour (juce::Colour (0x22ffffff));
    for (float d = -48.f; d <= 12.f; d += 12.f) { g.drawLine (X (d), a.getY(), X (d), a.getBottom(), 1.f); g.drawLine (a.getX(), Y (d), a.getRight(), Y (d), 1.f); }
    g.setColour (juce::Colour (0x66ffffff)); g.drawLine (X (-48.f), Y (-48.f), X (12.f), Y (12.f), 1.f);
    auto p = proc.currentParams(); curveClip.update (p);
    juce::Path path; bool first = true;
    for (int i = 0; i <= 240; ++i)
    {
        const float inDb = -48.f + 60.f * (float) i / 240.f, x = titclip::dbToLin (inDb), y = std::abs (curveClip.process (x));
        const float px = X (inDb), py = Y (titclip::linToDb (y)); if (first) { path.startNewSubPath (px, py); first = false; } else path.lineTo (px, py);
    }
    g.setColour (colCurve); g.strokePath (path, juce::PathStrokeType (2.2f));
    g.setColour (juce::Colours::white.withAlpha (0.6f)); g.setFont (juce::FontOptions (11.f));
    g.drawText ("0 dB", (int) X (0.f) - 20, (int) a.getBottom() - 14, 40, 12, juce::Justification::centred); g.drawText ("in", (int) a.getRight() - 16, (int) a.getBottom() - 14, 16, 12, juce::Justification::centredRight);
}
