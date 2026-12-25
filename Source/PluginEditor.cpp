#include "PluginEditor.h"

namespace
{
PedalPanel::Spec gateSpec()
{
    PedalPanel::Spec s;
    s.title = "CHUG GATE";
    s.chassis = juce::Colour (0xff2a3328);
    s.accent = juce::Colour (0xff7dce6a);
    s.onId = rf::ParameterIds::gateOn;
    s.knobs = { { rf::ParameterIds::gateThreshold, "THRESH" },
                { rf::ParameterIds::gateTight, "TIGHT" },
                { rf::ParameterIds::gateRange, "RANGE" } };
    s.gateLed = true;
    return s;
}

PedalPanel::Spec boostSpec()
{
    PedalPanel::Spec s;
    s.title = "TIGHT BOOST";
    s.chassis = juce::Colour (0xff3a3220);
    s.accent = juce::Colour (0xffe0b14a);
    s.onId = rf::ParameterIds::boostOn;
    s.knobs = { { rf::ParameterIds::boostDrive, "DRIVE" },
                { rf::ParameterIds::boostTight, "TIGHT" },
                { rf::ParameterIds::boostBite, "BITE" },
                { rf::ParameterIds::boostLevel, "LEVEL" } };
    return s;
}

PedalPanel::Spec subSpec()
{
    PedalPanel::Spec s;
    s.title = "SUB / OCTAVE";
    s.chassis = juce::Colour (0xff2a2438);
    s.accent = juce::Colour (0xffb48cff);
    s.onId = rf::ParameterIds::subOn;
    s.knobs = { { rf::ParameterIds::subMinus, "SUB -1" },
                { rf::ParameterIds::octPlus, "OCT +1" },
                { rf::ParameterIds::subFilter, "FILTER" },
                { rf::ParameterIds::subBlend, "BLEND" } };
    return s;
}

PedalPanel::Spec dirtSpec()
{
    PedalPanel::Spec s;
    s.title = "HEAVY DIRT";
    s.chassis = juce::Colour (0xff3a1e1c);
    s.accent = juce::Colour (0xffe25a3c);
    s.onId = rf::ParameterIds::dirtOn;
    s.choiceId = rf::ParameterIds::dirtVoicing;
    s.choices = { "Tight Chug", "Chainsaw", "Rodent Crunch", "Doom Fuzz" };
    s.knobs = { { rf::ParameterIds::dirtGain, "GAIN" },
                { rf::ParameterIds::dirtTone, "TONE" },
                { rf::ParameterIds::dirtContour, "CONTOUR" },
                { rf::ParameterIds::dirtBlend, "BLEND" },
                { rf::ParameterIds::dirtLevel, "LEVEL" } };
    return s;
}

PedalPanel::Spec dblSpec()
{
    PedalPanel::Spec s;
    s.title = "STEREO DOUBLER";
    s.chassis = juce::Colour (0xff1c3034);
    s.accent = juce::Colour (0xff4ec8d4);
    s.onId = rf::ParameterIds::dblOn;
    s.knobs = { { rf::ParameterIds::dblSpread, "SPREAD" },
                { rf::ParameterIds::dblDetune, "DETUNE" },
                { rf::ParameterIds::dblTilt, "TILT" },
                { rf::ParameterIds::dblWidth, "WIDTH" },
                { rf::ParameterIds::dblMonoLow, "MONO LOW" } };
    return s;
}

PedalPanel::Spec cabSpec()
{
    PedalPanel::Spec s;
    s.title = "CAB SIM";
    s.chassis = juce::Colour (0xff32261c);
    s.accent = juce::Colour (0xffd08a4a);
    s.onId = rf::ParameterIds::cabOn;
    s.choiceId = rf::ParameterIds::cabType;
    s.choices = { "4x12 Modern", "4x12 Vintage", "4x12 Doom", "2x12 Industrial" };
    s.knobs = { { rf::ParameterIds::cabThump, "THUMP" },
                { rf::ParameterIds::cabAir, "AIR" } };
    return s;
}
} // namespace

RiffFattenatorEditor::RiffFattenatorEditor (RiffFattenatorProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      eqPanel (p.apvts),
      limiterPanel (p.apvts)
{
    setLookAndFeel (&lookAndFeel);

    brand.setText ("RIFF FATTENATOR", juce::dontSendNotification);
    brand.setFont (juce::Font (juce::FontOptions (20.0f, juce::Font::bold)));
    brand.setColour (juce::Label::textColourId, RFLookAndFeel::amber());
    addAndMakeVisible (brand);

    vendor.setText ("Relyea", juce::dontSendNotification);
    vendor.setColour (juce::Label::textColourId, RFLookAndFeel::muted());
    addAndMakeVisible (vendor);

    rebuildPresetMenu();
    presetBox.onChange = [this]
    {
        const int id = presetBox.getSelectedId();
        if (id >= 1 && id < 1000)
            processor.setCurrentProgram (id - 1);
        else if (id >= 1000)
            processor.setCurrentProgram (processor.getNumFactoryPresets() + (id - 1000));
        refreshPresetBox();
    };
    addAndMakeVisible (presetBox);
    addAndMakeVisible (prevPreset);
    addAndMakeVisible (nextPreset);
    addAndMakeVisible (savePreset);
    addAndMakeVisible (loadPreset);
    prevPreset.onClick = [this] { stepPreset (-1); };
    nextPreset.onClick = [this] { stepPreset (1); };
    savePreset.onClick = [this] { savePresetClicked(); };
    loadPreset.onClick = [this] { loadPresetClicked(); };

    mixKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    mixKnob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible (mixKnob);
    mixLabel.setText ("MIX", juce::dontSendNotification);
    mixLabel.setJustificationType (juce::Justification::centred);
    mixLabel.setColour (juce::Label::textColourId, RFLookAndFeel::muted());
    addAndMakeVisible (mixLabel);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, rf::ParameterIds::mix, mixKnob);

    inputMeter.title = "IN";
    outputMeter.title = "OUT";
    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);

    auto setupTrim = [this] (juce::Slider& s, juce::Label& lab, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 54, 14);
        addAndMakeVisible (s);
        lab.setText (text, juce::dontSendNotification);
        lab.setJustificationType (juce::Justification::centred);
        lab.setColour (juce::Label::textColourId, RFLookAndFeel::muted());
        addAndMakeVisible (lab);
    };
    setupTrim (inputTrim, inputTrimLabel, "TRIM");
    setupTrim (outputTrim, outputTrimLabel, "TRIM");
    inputTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, rf::ParameterIds::inputTrim, inputTrim);
    outputTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, rf::ParameterIds::outputTrim, outputTrim);

    pedals[0] = std::make_unique<PedalPanel> (processor.apvts, gateSpec());
    pedals[1] = std::make_unique<PedalPanel> (processor.apvts, boostSpec());
    pedals[2] = std::make_unique<PedalPanel> (processor.apvts, subSpec());
    pedals[3] = std::make_unique<PedalPanel> (processor.apvts, dirtSpec());
    pedals[4] = std::make_unique<PedalPanel> (processor.apvts, dblSpec());
    pedals[5] = std::make_unique<PedalPanel> (processor.apvts, cabSpec());
    for (auto& pedal : pedals)
        addAndMakeVisible (*pedal);

    addAndMakeVisible (eqPanel);
    addAndMakeVisible (limiterPanel);

    refreshPresetBox();
    setResizable (true, true);
    setResizeLimits (1280, 680, 1900, 1040);
    setSize (1520, 760);
    startTimerHz (30);
}

RiffFattenatorEditor::~RiffFattenatorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void RiffFattenatorEditor::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    const auto& factory = rf::getFactoryPresets();
    juce::String lastCategory;
    for (int i = 0; i < static_cast<int> (factory.size()); ++i)
    {
        const juce::String category (factory[static_cast<size_t> (i)].category);
        if (category != lastCategory)
        {
            presetBox.addSectionHeading (category == "Factory" ? "Factory Presets" : category);
            lastCategory = category;
        }
        presetBox.addItem (factory[static_cast<size_t> (i)].name, i + 1);
    }

    processor.refreshUserPresets();
    presetBox.addSectionHeading ("User Presets");
    const auto& users = processor.getUserPresets();
    for (int i = 0; i < static_cast<int> (users.size()); ++i)
        presetBox.addItem (users[static_cast<size_t> (i)].name, 1000 + i);
}

void RiffFattenatorEditor::stepPreset (int delta)
{
    const int n = processor.getNumPrograms();
    if (n <= 0)
        return;
    int current = processor.getCurrentProgram();
    if (current < 0)
        current = 0;
    processor.setCurrentProgram ((current + delta + n) % n);
    rebuildPresetMenu();
    refreshPresetBox();
}

void RiffFattenatorEditor::savePresetClicked()
{
    auto dir = rf::getUserPresetDirectory();
    dir.createDirectory();
    fileChooser = std::make_shared<juce::FileChooser> (
        "Save Riff Fattenator Preset",
        dir.getChildFile ("Untitled.rfpreset"),
        "*.rfpreset");

    constexpr auto browserFlags = juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting;

    fileChooser->launchAsync (browserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;
        if (processor.saveUserPreset (file))
        {
            rebuildPresetMenu();
            refreshPresetBox();
        }
    });
}

void RiffFattenatorEditor::loadPresetClicked()
{
    auto dir = rf::getUserPresetDirectory();
    dir.createDirectory();
    fileChooser = std::make_shared<juce::FileChooser> (
        "Load Riff Fattenator Preset",
        dir,
        "*.rfpreset");

    constexpr auto browserFlags = juce::FileBrowserComponent::openMode
                                | juce::FileBrowserComponent::canSelectFiles;

    fileChooser->launchAsync (browserFlags, [this] (const juce::FileChooser& chooser)
    {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;
        if (processor.loadUserPreset (file))
        {
            rebuildPresetMenu();
            refreshPresetBox();
        }
    });
}

void RiffFattenatorEditor::refreshPresetBox()
{
    const int program = processor.getCurrentProgram();
    if (program >= 0 && program < processor.getNumFactoryPresets())
        presetBox.setSelectedId (program + 1, juce::dontSendNotification);
    else if (program >= processor.getNumFactoryPresets())
        presetBox.setSelectedId (1000 + (program - processor.getNumFactoryPresets()), juce::dontSendNotification);
    else
        presetBox.setText (processor.getCurrentPresetName(), juce::dontSendNotification);
}

void RiffFattenatorEditor::timerCallback()
{
    inputMeter.setLevels (processor.engine.inputMeter.rmsL.load(),
                          processor.engine.inputMeter.rmsR.load(),
                          processor.engine.inputMeter.peakL.load(),
                          processor.engine.inputMeter.peakR.load(),
                          processor.engine.inputMeter.clip.load());
    outputMeter.setLevels (processor.engine.outputMeter.rmsL.load(),
                           processor.engine.outputMeter.rmsR.load(),
                           processor.engine.outputMeter.peakL.load(),
                           processor.engine.outputMeter.peakR.load(),
                           processor.engine.outputMeter.clip.load());
    limiterPanel.setGainReduction (processor.engine.gainReductionDb.load());

    const bool gateOn = processor.apvts.getRawParameterValue (rf::ParameterIds::gateOn)->load() >= 0.5f;
    pedals[0]->setLiveLed (gateOn, processor.engine.gateOpen.load());
    for (int i = 1; i < 6; ++i)
    {
        const bool on = processor.apvts.getRawParameterValue (rf::kPedalOnIds[static_cast<size_t> (i)])->load() >= 0.5f;
        pedals[i]->setLiveLed (on, true);
    }
    refreshPresetBox();
}

void RiffFattenatorEditor::paint (juce::Graphics& g)
{
    g.fillAll (RFLookAndFeel::bg());

    juce::ColourGradient header (juce::Colour (0xff2c333a), 0.0f, 0.0f,
                                 juce::Colour (0xff14171a), 0.0f, 78.0f, false);
    g.setGradientFill (header);
    g.fillRect (0, 0, getWidth(), 78);
    g.setColour (RFLookAndFeel::steel());
    g.drawLine (0.0f, 78.0f, static_cast<float> (getWidth()), 78.0f, 1.0f);

    auto deck = getLocalBounds().withTrimmedTop (78).reduced (8).toFloat();
    juce::ColourGradient metal (juce::Colour (0xff2a2e33), deck.getX(), deck.getY(),
                                juce::Colour (0xff171a1d), deck.getX(), deck.getBottom(), false);
    g.setGradientFill (metal);
    g.fillRoundedRectangle (deck, 8.0f);

    juce::Random rng (42);
    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int i = 0; i < 180; ++i)
    {
        const float x = deck.getX() + rng.nextFloat() * deck.getWidth();
        const float y = deck.getY() + rng.nextFloat() * deck.getHeight();
        g.fillRect (x, y, 18.0f + rng.nextFloat() * 40.0f, 1.0f);
    }
}

void RiffFattenatorEditor::resized()
{
    auto r = getLocalBounds();
    auto top = r.removeFromTop (78).reduced (12, 8);
    auto mixArea = top.removeFromRight (78);
    mixLabel.setBounds (mixArea.removeFromTop (14));
    mixKnob.setBounds (mixArea.reduced (10, 0));

    brand.setBounds (top.removeFromLeft (188));
    vendor.setBounds (top.removeFromLeft (62));
    prevPreset.setBounds (top.removeFromLeft (26).withSizeKeepingCentre (26, 28));
    presetBox.setBounds (top.removeFromLeft (250).reduced (3, 16));
    nextPreset.setBounds (top.removeFromLeft (26).withSizeKeepingCentre (26, 28));
    savePreset.setBounds (top.removeFromLeft (54).reduced (2, 16));
    loadPreset.setBounds (top.removeFromLeft (54).reduced (2, 16));

    r.reduce (12, 10);
    auto left = r.removeFromLeft (88);
    inputMeter.setBounds (left.removeFromTop (left.getHeight() - 96));
    inputTrimLabel.setBounds (left.removeFromTop (16));
    inputTrim.setBounds (left);

    auto right = r.removeFromRight (292);
    eqPanel.setBounds (right.removeFromTop (248));
    right.removeFromTop (8);
    auto outMeterArea = right.removeFromRight (82);
    outputMeter.setBounds (outMeterArea.removeFromTop (outMeterArea.getHeight() - 90));
    outputTrimLabel.setBounds (outMeterArea.removeFromTop (16));
    outputTrim.setBounds (outMeterArea);
    right.removeFromRight (8);
    limiterPanel.setBounds (right);

    r.removeFromLeft (8);
    r.removeFromRight (8);
    const int gap = 8;
    const int pw = (r.getWidth() - gap * 5) / 6;
    for (int i = 0; i < 6; ++i)
        pedals[i]->setBounds (r.getX() + i * (pw + gap), r.getY(), pw, r.getHeight());
}
