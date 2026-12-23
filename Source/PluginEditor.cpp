#include "PluginEditor.h"
#include "BinaryData.h"

static const juce::Colour kPink (0xffff2fb0);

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
    addKnob (drive, "inDb", "DRIVE", " dB", 1); addKnob (thr, "thrDb", "THRESHOLD", " dB", 1); addKnob (out, "outDb", "OUTPUT", " dB", 1);
    addKnob (sat, "sat", "SATURATOR", " %", 0); addKnob (ceilK, "ceilDb", "CEILING", " dB", 1);
    ceilK.s.setSliderStyle (juce::Slider::LinearHorizontal); ceilK.s.setTextBoxStyle (juce::Slider::TextBoxRight, false, 64, 18); ceilK.s.setColour (juce::Slider::trackColourId, kPink); ceilK.s.setColour (juce::Slider::thumbColourId, juce::Colours::white);
    auto modeBtn = [this] (juce::TextButton& b, int m)
    {
        b.setClickingTogglesState (false); b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xcc101016)); b.setColour (juce::TextButton::buttonOnColourId, kPink);
        b.setColour (juce::TextButton::textColourOffId, juce::Colours::white); b.setColour (juce::TextButton::textColourOnId, juce::Colours::black);
        b.onClick = [this, m] { if (auto* pr = proc.apvts.getParameter ("mode")) { pr->beginChangeGesture(); pr->setValueNotifyingHost (pr->convertTo0to1 ((float) m)); pr->endChangeGesture(); } };
        content.addAndMakeVisible (b);
    };
    modeBtn (bAnalog, 0); modeBtn (bDigital, 1);
    cbOs.addItemList ({ "Off", "2x", "4x", "8x", "16x" }, 1); cbType.addItemList ({ "Hard clip", "Soft clip Classic", "Soft clip Pro" }, 1);
    for (auto* c : { &cbOs, &cbType }) { c->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xcc101016)); c->setColour (juce::ComboBox::textColourId, juce::Colours::white); c->setColour (juce::ComboBox::outlineColourId, juce::Colour (0x55ffffff)); c->setColour (juce::ComboBox::arrowColourId, kPink); content.addAndMakeVisible (*c); }
    lOs.setText ("OVERSAMPLING", juce::dontSendNotification); lType.setText ("CLIP TYPE", juce::dontSendNotification);
    for (auto* l : { &lOs, &lType }) { l->setFont (juce::FontOptions (12.f, juce::Font::bold)); l->setColour (juce::Label::textColourId, juce::Colours::white); content.addAndMakeVisible (*l); }
    osA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "os", cbOs);
    typeA = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "type", cbType);
    ceilOn.setColour (juce::ToggleButton::textColourId, juce::Colours::white); ceilOn.setColour (juce::ToggleButton::tickColourId, kPink); content.addAndMakeVisible (ceilOn);
    ceilA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "ceilOn", ceilOn);
    content.addAndMakeVisible (bPreset); bPreset.onClick = [this] { showPresetMenu(); };
    setResizeLimits (608, 368, 1520, 920); setResizable (true, true); if (auto* c = getConstrainer()) c->setFixedAspectRatio (760.0 / 460.0);
    setSize (760, 460); refreshMode(); startTimerHz (30);
}

void TitClipEditor::refreshMode()
{
    const int m = (int) proc.apvts.getRawParameterValue ("mode")->load();
    if (m == shownMode) return;
    shownMode = m; const bool dig = m == 1;
    bAnalog.setToggleState (! dig, juce::dontSendNotification); bDigital.setToggleState (dig, juce::dontSendNotification);
    drive.l.setText (dig ? "INPUT" : "DRIVE", juce::dontSendNotification); thr.l.setText (dig ? "CLIP LEVEL" : "THRESHOLD", juce::dontSendNotification);
    for (auto* c : { (juce::Component*) &sat.s, (juce::Component*) &sat.l, (juce::Component*) &ceilK.s, (juce::Component*) &ceilK.l, (juce::Component*) &cbType, (juce::Component*) &lType, (juce::Component*) &ceilOn })
        c->setEnabled (dig), c->setAlpha (dig ? 1.f : 0.35f);
    content.repaint();
}

void TitClipEditor::timerCallback() { refreshMode(); content.repaint (curveArea.getUnion (meterIn).getUnion (meterOut).expanded (6)); }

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
    juce::Component::SafePointer<TitClipEditor> sf (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&bPreset), [sf, names] (int r)
    {
        if (sf == nullptr || r == 0) return;
        auto refresh = [sf] { sf->bPreset.setButtonText (sf->presetName.isNotEmpty() ? sf->presetName : "Preset"); sf->resized(); };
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
    auto top = r.removeFromTop (190);
    meterIn = top.removeFromLeft (70); meterOut = top.removeFromRight (70); curveArea = top.reduced (10, 0);
    r.removeFromTop (8);
    panelMain = r.removeFromTop (r.getHeight() * 55 / 100); panelOpt = r;
    auto place = [] (Knob& k, juce::Rectangle<int> b) { k.l.setBounds (b.removeFromTop (18)); k.s.setBounds (b); };
    auto m = panelMain.reduced (10, 6); m.removeFromTop (18); const int w = m.getWidth() / 4;
    place (drive, m.removeFromLeft (w)); place (thr, m.removeFromLeft (w)); place (sat, m.removeFromLeft (w)); place (out, m);
    auto o = panelOpt.reduced (14, 6); o.removeFromTop (18);
    auto modes = o.removeFromLeft (150); bAnalog.setBounds (modes.removeFromTop (modes.getHeight() / 2).reduced (0, 4)); bDigital.setBounds (modes.reduced (0, 4));
    o.removeFromLeft (10);
    auto c1 = o.removeFromLeft (150); lOs.setBounds (c1.removeFromTop (16)); cbOs.setBounds (c1.removeFromTop (28)); 
    o.removeFromLeft (10);
    auto c2 = o.removeFromLeft (170); lType.setBounds (c2.removeFromTop (16)); cbType.setBounds (c2.removeFromTop (28));
    o.removeFromLeft (10);
    ceilOn.setBounds (o.removeFromTop (24)); ceilK.l.setBounds ({}); ceilK.s.setBounds (o.removeFromTop (28).withTrimmedRight (0));
}

void TitClipEditor::drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float v, const char* name)
{
    g.setColour (juce::Colour (0x30000000)); g.fillRoundedRectangle (r.toFloat(), 8.f);
    g.setColour (juce::Colour (0x55ffffff)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 8.f, 1.f);
    g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.drawText (name, r.removeFromTop (20), juce::Justification::centred);
    r = r.reduced (24, 6); r.removeFromBottom (4);
    const float db = juce::jlimit (-60.f, 6.f, juce::Decibels::gainToDecibels (v, -60.f)), f = (db + 60.f) / 66.f;
    g.setColour (juce::Colour (0xff1a1a22)); g.fillRoundedRectangle (r.toFloat(), 3.f);
    g.setColour (db > 0.f ? juce::Colour (0xffff3030) : kPink); g.fillRoundedRectangle (r.toFloat().withTop (r.getBottom() - f * (float) r.getHeight()), 3.f);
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
    auto box = [&] (juce::Rectangle<int> r, const char* title)
    {
        g.setColour (juce::Colour (0x22000000)); g.fillRoundedRectangle (r.toFloat(), 10.f);
        g.setColour (juce::Colour (0x55ffffff)); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.f, 1.f);
        g.setColour (kPink); g.setFont (juce::FontOptions (12.f, juce::Font::bold)); g.drawText (title, r.getX() + 14, r.getY() + 4, r.getWidth() - 28, 16, juce::Justification::centredLeft);
    };
    g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (24.f, juce::Font::bold)); g.drawText ("TIT CLIP", 28, 10, 200, 32, juce::Justification::centredLeft);
    g.setColour (juce::Colours::white.withAlpha (0.7f)); g.setFont (juce::FontOptions (13.f)); g.drawText ("Clipper", 140, 14, 200, 32, juce::Justification::centredLeft);
    box (panelMain, "CLIP"); box (panelOpt, "MODE");
    smIn = juce::jmax (proc.inPeak.load(), smIn * 0.9f); smOut = juce::jmax (proc.outPeak.load(), smOut * 0.9f);
    drawMeter (g, meterIn, smIn, "IN"); drawMeter (g, meterOut, smOut, "OUT");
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
    g.setColour (kPink); g.strokePath (path, juce::PathStrokeType (2.2f));
    g.setColour (juce::Colours::white.withAlpha (0.6f)); g.setFont (juce::FontOptions (11.f));
    g.drawText ("0 dB", (int) X (0.f) - 20, (int) a.getBottom() - 14, 40, 12, juce::Justification::centred); g.drawText ("in", (int) a.getRight() - 16, (int) a.getBottom() - 14, 16, 12, juce::Justification::centredRight);
}
