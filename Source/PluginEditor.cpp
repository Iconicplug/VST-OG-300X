#include "PluginEditor.h"
#include "BinaryData.h"

static constexpr int designW = 1344, designH = 767;

Switch::Switch (juce::RangedAudioParameter& param, juce::Rectangle<int> b, int n, bool inv)
    : body (b), positions (n), inverted (inv),
      attachment (param, [this] (float v) { index = juce::roundToInt (v); repaint(); })
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void Switch::paint (juce::Graphics& g)
{
    const auto r = body.toFloat();
    const bool vertical = r.getHeight() > r.getWidth();
    const float thick = juce::jmin (r.getWidth(), r.getHeight());
    g.setColour (juce::Colour (0xff8d8d90));
    g.drawRoundedRectangle (r.expanded (1.0f), thick * 0.5f + 1.0f, 1.2f);
    g.setColour (juce::Colour (0xff111113));
    g.fillRoundedRectangle (r, thick * 0.5f);

    const int visual = inverted ? positions - 1 - index : index;
    const float t = (float) visual / (float) (positions - 1);
    const float travel = (vertical ? r.getHeight() : r.getWidth()) - thick;
    const juce::Point<float> c (r.getX() + thick * 0.5f + (vertical ? 0.0f : travel * t),
                                r.getY() + thick * 0.5f + (vertical ? travel * t : 0.0f));
    const auto ball = juce::Rectangle<float> (thick - 3, thick - 3).withCentre (c);
    g.setGradientFill ({ juce::Colour (0xfff4f4f4), ball.getX(), ball.getY(),
                         juce::Colour (0xff626266), ball.getRight(), ball.getBottom(), true });
    g.fillEllipse (ball);
}

void Switch::mouseDown (const juce::MouseEvent& e)
{
    int visual;
    if (positions == 2)
        visual = 1 - (inverted ? 1 - index : index);
    else
    {
        const float t = (float) (e.y - body.getY()) / (float) body.getHeight();
        visual = juce::jlimit (0, positions - 1, (int) std::floor (t * (float) positions));
    }
    attachment.setValueAsCompleteGesture ((float) (inverted ? positions - 1 - visual : visual));
}

void Panel::addKnob (const char* id, int x, int y, int radius, juce::uint32 tint)
{
    auto* k = knobs.add (new Knob());
    k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    k->setRotaryParameters (juce::degreesToRadians (210.0f), juce::degreesToRadians (510.0f), true);
    k->getProperties().set ("tint", (juce::int64) tint);
    k->setPopupDisplayEnabled (true, false, this);
    k->setBounds (x - radius - 4, y - radius - 4, 2 * radius + 8, 2 * radius + 8);
    addAndMakeVisible (k);
    auto* param = proc.apvts.getParameter (id);
    knobAttachments.add (new juce::SliderParameterAttachment (*param, *k));
    k->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
    k->textFromValueFunction = [name = param->getName (32)] (double v) { return name + ": " + juce::String (v, 2); };
}

void Panel::addSwitch (const char* id, juce::Rectangle<int> hit, juce::Rectangle<int> body, int positions, bool inverted)
{
    auto* s = switches.add (new Switch (*proc.apvts.getParameter (id),
                                        body.translated (-hit.getX(), -hit.getY()), positions, inverted));
    s->setBounds (hit);
    addAndMakeVisible (s);
}

void Panel::addButton (juce::Button& b, juce::Rectangle<int> area)
{
    b.setBounds (area);
    b.setAlpha (0.0f);   // el arte del botón está en el fondo
    b.setMouseCursor (juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible (b);
}

Panel::Panel (OG300XAudioProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    background = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);

    const juce::uint32 white = 0xffeeeeee, red = 0xffe03a3a, orange = 0xfff0a030;
    addKnob ("inputGain", 128, 248, 40, white);    addKnob ("compressor", 128, 377, 35, white);
    addKnob ("trackingSens", 128, 504, 34, white); addKnob ("pitchShift", 403, 377, 39, white);
    addKnob ("glide", 403, 504, 34, white);        addKnob ("detune", 403, 631, 34, white);
    addKnob ("cutoff", 674, 248, 40, red);         addKnob ("resonance", 674, 377, 35, red);
    addKnob ("envMod", 674, 504, 34, red);         addKnob ("attack", 674, 631, 34, orange);
    addKnob ("keyTrack", 786, 631, 23, white);     addKnob ("lfoRate", 948, 248, 40, red);
    addKnob ("lfoDepth", 948, 377, 35, white);     addKnob ("synthLevel", 1112, 248, 40, red);
    addKnob ("hexFuzz", 1112, 377, 35, orange);    addKnob ("chorusRate", 1112, 504, 34, orange);
    addKnob ("masterOut", 1112, 631, 34, white);

    addSwitch ("source",   { 116, 604, 70, 52 },  { 119, 608, 18, 44 }, 3);
    addSwitch ("mode",     { 390, 208, 110, 72 }, { 394, 221, 18, 50 }, 4);
    addSwitch ("waveform", { 500, 606, 84, 52 },  { 505, 610, 18, 44 }, 2);
    addSwitch ("envMode",  { 772, 478, 78, 52 },  { 777, 482, 18, 44 }, 3);
    addSwitch ("lfoWave",  { 934, 480, 82, 50 },  { 939, 483, 18, 44 }, 2);
    addSwitch ("lfoTarget",{ 934, 604, 66, 52 },  { 939, 608, 18, 44 }, 3);
    addSwitch ("chorus",   { 1210, 350, 56, 52 }, { 1213, 354, 18, 44 }, 3);
    addSwitch ("dryBlend", { 1210, 480, 56, 50 }, { 1213, 483, 18, 44 }, 2, true);
    addSwitch ("polyMode", { 824, 730, 160, 26 }, { 828, 735, 30, 16 }, 2);
    addSwitch ("outputLimiter", { 1152, 730, 140, 26 }, { 1156, 735, 30, 16 }, 2);

    presetBox.setTextWhenNothingSelected ("PRESET: -- SELECT --");
    for (int i = 0; i < proc.presets.getNumPresets(); ++i)
        presetBox.addItem ("PRESET: " + juce::String (i + 1).paddedLeft ('0', 2) + " - "
                           + proc.presets.getPresetName (i).toUpperCase(), i + 1);
    presetBox.onChange = [this] { if (presetBox.getSelectedId() > 0) proc.presets.loadPreset (presetBox.getSelectedId() - 1); };
    presetBox.setBounds (418, 33, 316, 38);
    addAndMakeVisible (presetBox);

    addButton (prev, { 738, 32, 34, 40 });  prev.onClick = [this] { proc.presets.step (-1); };
    addButton (next, { 774, 32, 34, 40 });  next.onClick = [this] { proc.presets.step (1); };
    addButton (save, { 823, 32, 52, 40 });  save.onClick = [this] { chooseFile (true); };
    addButton (load, { 877, 32, 50, 40 });  load.onClick = [this] { chooseFile (false); };

    auto toggle = [this] (const char* id)
    {
        auto* param = proc.apvts.getParameter (id);
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
        param->endChangeGesture();
    };
    addButton (bypass, { 1141, 32, 59, 40 });         bypass.onClick = [toggle] { toggle ("bypass"); };
    addButton (tracking, { 1210, 32, 77, 40 });       tracking.onClick = [toggle] { toggle ("fastTracking"); };
    addButton (oversampling, { 1000, 730, 140, 26 }); oversampling.onClick = [toggle] { toggle ("oversampling"); };

    setSize (designW, designH);
    startTimerHz (30);
}

Panel::~Panel() { setLookAndFeel (nullptr); }

void Panel::chooseFile (bool saving)
{
    chooser = std::make_unique<juce::FileChooser> (saving ? "Guardar preset" : "Cargar preset",
        juce::File::getSpecialLocation (juce::File::userDocumentsDirectory), "*.og300x");
    const int flags = juce::FileBrowserComponent::canSelectFiles
                    | (saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                              : juce::FileBrowserComponent::openMode);
    chooser->launchAsync (flags, [safe = juce::Component::SafePointer<Panel> (this), saving] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (safe == nullptr || file == juce::File()) return;
        const bool ok = saving ? safe->proc.presets.saveToFile (file.withFileExtension ("og300x"))
                               : safe->proc.presets.loadFromFile (file);
        if (! ok)
            juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOk (juce::MessageBoxIconType::WarningIcon,
                "OG-300X", saving ? "No se pudo guardar el archivo." : "El archivo no es un preset de OG-300X."), nullptr);
    });
}

void Panel::timerCallback()
{
    inLevel = juce::jmax (proc.inputPeak.exchange (0.0f), inLevel * 0.82f);
    outLevel = juce::jmax (proc.outputPeak.exchange (0.0f), outLevel * 0.82f);
    clipHold = inLevel >= 0.99f ? 30 : juce::jmax (0, clipHold - 1);
    lfoPhase = std::fmod (lfoPhase + proc.apvts.getRawParameterValue ("lfoRate")->load() / 30.0f, 1.0f);

    const int idx = proc.presets.getCurrentIndex();
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    const auto name = proc.presets.getCurrentName();
    if (idx < 0 && name.isNotEmpty())
        presetBox.setText ("USER: " + name.toUpperCase(), juce::dontSendNotification);
    repaint();
}

void Panel::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());
    auto value = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };

    auto led = [&g] (float x, float y, bool on, juce::Colour c)
    {
        if (on) { g.setColour (c.withAlpha (0.3f)); g.fillEllipse (x - 13, y - 13, 26, 26); }
        g.setColour (juce::Colour (0xff2a1010));    g.fillEllipse (x - 8, y - 8, 16, 16);
        g.setColour (on ? c : c.withMultipliedBrightness (0.3f)); g.fillEllipse (x - 6, y - 6, 12, 12);
        g.setColour (juce::Colours::white.withAlpha (on ? 0.8f : 0.2f)); g.fillEllipse (x - 3, y - 4, 4, 4);
    };
    const juce::Colour amber (0xffffb428), redLed (0xffff3030);
    led (220, 227, inLevel > 0.01f, amber);
    led (271, 227, clipHold > 0, redLed);
    led (514, 567, value ("waveform") > 0.5f, amber);
    led (948, 442, value ("lfoDepth") > 0.001f && lfoPhase < 0.5f, redLed);
    led (948, 567, value ("lfoDepth") > 0.001f, redLed);
    led (1222, 298, value ("chorus") > 0.5f, redLed);
    led (1014, 743, value ("oversampling") > 0.5f, amber);

    auto meter = [&g] (float y, float level)
    {
        const float db = juce::Decibels::gainToDecibels (level, -60.0f);
        for (int i = 0; i < 14; ++i)
        {
            const auto c = i < 9 ? juce::Colour (0xff40d860) : i < 12 ? juce::Colour (0xffffb428) : juce::Colour (0xffff3030);
            g.setColour (db > -42.0f + 3.0f * (float) i ? c : c.withMultipliedBrightness (0.22f));
            g.fillRect (1030.0f + (float) i * 6.6f, y, 4.6f, 13.0f);
        }
    };
    meter (34.0f, inLevel);
    meter (56.0f, outLevel);

    if (value ("bypass") > 0.5f)
    {
        g.setColour (redLed.withAlpha (0.35f));
        g.fillRoundedRectangle (1142, 33, 57, 38, 5);
    }
    g.setColour (juce::Colour (0xffd8d8d8));
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawFittedText (value ("fastTracking") > 0.5f ? "TRACKING\nFAST" : "TRACKING\nSMOOTH",
                      1211, 33, 76, 38, juce::Justification::centred, 2);
}

OG300XAudioProcessorEditor::OG300XAudioProcessorEditor (OG300XAudioProcessor& p)
    : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setTransform (juce::AffineTransform::scale (700.0f / designW, 400.0f / designH));
    setResizable (false, false);
    setSize (700, 400);
}
