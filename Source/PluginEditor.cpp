#include "PluginEditor.h"
#include "Parameters.h"

namespace
{
    constexpr int kEditorW = 1320;
    constexpr int kEditorH = 720;
}

StompPedal::StompPedal (RiffFattenatorProcessor& p, Spec s)
    : proc (p), spec (std::move (s))
{
    title.setText (spec.title, juce::dontSendNotification);
    title.setJustificationType (juce::Justification::centred);
    title.setColour (juce::Label::textColourId, juce::Colours::white);
    title.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (title);
    addAndMakeVisible (led);
    addAndMakeVisible (gateLed);
    addAndMakeVisible (foot);

    foot.onClick = [this]
    {
        if (auto* param = proc.apvts.getParameter (spec.bypassParam))
        {
            const bool engaged = foot.getToggleState();
            const bool bypass = spec.invertBypass ? ! engaged : engaged;
            param->setValueNotifyingHost (bypass ? 1.0f : 0.0f);
        }
    };

    startTimerHz (24);
    syncFootswitch();
}

LabeledKnob& StompPedal::addKnob (const juce::String& label, const juce::String& paramId)
{
    auto* k = knobs.add (new LabeledKnob (label, spec.accent));
    addAndMakeVisible (k);
    attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider));
    resized();
    return *k;
}

juce::ComboBox& StompPedal::addChoice (const juce::String& paramId)
{
    choice = std::make_unique<juce::ComboBox>();
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (paramId)))
        choice->addItemList (p->choices, 1);
    addAndMakeVisible (*choice);
    choiceAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, paramId, *choice);
    resized();
    return *choice;
}

void StompPedal::syncFootswitch()
{
    const bool bypass = proc.apvts.getRawParameterValue (spec.bypassParam)->load() >= 0.5f;
    const bool engaged = spec.invertBypass ? ! bypass : bypass;
    foot.setToggleState (engaged, juce::dontSendNotification);
    led.setOn (engaged, spec.accent);

    if (gateOpenSrc)
        gateLed.setOn (engaged && gateOpenSrc(), juce::Colour (0xff7CFF6B));
    else
        gateLed.setVisible (false);
}

void StompPedal::timerCallback() { syncFootswitch(); }

void StompPedal::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 10.0f);

    juce::ColourGradient chassis (spec.chassis.brighter (0.12f), r.getX(), r.getY(),
                                  spec.chassis.darker (0.25f), r.getX(), r.getBottom(), false);
    g.setGradientFill (chassis);
    g.fillRoundedRectangle (r, 10.0f);

    g.setColour (spec.accent.withAlpha (0.9f));
    g.fillRoundedRectangle (r.getX() + 10.0f, r.getY() + 8.0f, r.getWidth() - 20.0f, 4.0f, 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (r.reduced (0.8f), 10.0f, 1.2f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawRoundedRectangle (r.reduced (2.0f), 9.0f, 1.0f);

    // screws
    g.setColour (juce::Colour (0xff8b9198));
    const float s = 5.0f;
    for (auto c : { juce::Point<float> (10, 16), { r.getWidth() - 10, 16 },
                    { 10, r.getHeight() - 12 }, { r.getWidth() - 10, r.getHeight() - 12 } })
        g.fillEllipse (c.x - s * 0.5f, c.y - s * 0.5f, s, s);
}

void StompPedal::resized()
{
    auto r = getLocalBounds().reduced (8, 10);
    title.setBounds (r.removeFromTop (20));
    auto ledRow = r.removeFromTop (16);
    led.setBounds (ledRow.withSizeKeepingCentre (12, 12));
    if (gateOpenSrc)
        gateLed.setBounds (ledRow.removeFromRight (16).withSizeKeepingCentre (10, 10));

    auto footArea = r.removeFromBottom (46);
    foot.setBounds (footArea.withSizeKeepingCentre (40, 40));

    if (choice != nullptr)
        choice->setBounds (r.removeFromTop (22).reduced (4, 1));

    r.removeFromTop (6);
    const int n = knobs.size();
    if (n == 0)
        return;

    const int cols = n <= 1 ? 1 : 2;
    const int rows = (n + cols - 1) / cols;
    const int cellW = juce::jmin (70, juce::jmax (48, r.getWidth() / cols));
    const int cellH = juce::jmin (78, juce::jmax (62, r.getHeight() / juce::jmax (1, rows)));
    const int gridW = cellW * cols;
    const int gridH = cellH * rows;
    const int originX = r.getX() + (r.getWidth() - gridW) / 2;
    const int originY = r.getY() + juce::jmax (0, (r.getHeight() - gridH) / 2);

    for (int i = 0; i < n; ++i)
    {
        int col = i % cols;
        const int row = i / cols;
        int x = originX + col * cellW;
        if (cols == 2 && i == n - 1 && (n % 2) == 1)
            x = originX + cellW / 2; // centre a leftover last knob
        knobs[i]->setBounds (x, originY + row * cellH, cellW, cellH);
    }
}

RiffFattenatorEditor::RiffFattenatorEditor (RiffFattenatorProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      inputMeter ("IN", [this] (int ch) { return proc.getInputPeak (ch); }),
      outputMeter ("OUT", [this] (int ch) { return proc.getOutputPeak (ch); })
{
    setLookAndFeel (&lnf);

    brand.setText ("RIFF FATTENATOR", juce::dontSendNotification);
    brand.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    brand.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (brand);

    vendor.setText ("Relyea", juce::dontSendNotification);
    vendor.setFont (juce::Font (juce::FontOptions (14.0f)));
    vendor.setColour (juce::Label::textColourId, juce::Colour (0xfff0c14d));
    addAndMakeVisible (vendor);

    for (auto* b : { &prevBtn, &nextBtn, &saveBtn, &loadBtn })
        addAndMakeVisible (b);

    prevBtn.onClick = [this] { proc.presets.stepPreset (-1); rebuildPresetBox(); };
    nextBtn.onClick = [this] { proc.presets.stepPreset (1); rebuildPresetBox(); };
    saveBtn.onClick = [this] { savePresetClicked(); };
    loadBtn.onClick = [this] { loadPresetClicked(); };

    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] { applyPresetSelection(); };
    addAndMakeVisible (mixKnob);
    mixAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamIDs::mix, mixKnob.slider);

    addAndMakeVisible (inputMeter);
    addAndMakeVisible (outputMeter);
    addAndMakeVisible (inputTrim);
    addAndMakeVisible (outputTrim);
    inTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamIDs::inputTrim, inputTrim.slider);
    outTrimAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamIDs::outputTrim, outputTrim.slider);

    auto makePedal = [this] (StompPedal::Spec spec) { return std::make_unique<StompPedal> (proc, std::move (spec)); };

    gatePedal = makePedal ({ "CHUG GATE", juce::Colour (0xff243028), juce::Colour (0xff7CFF6B), ParamIDs::gateBypass, true });
    gatePedal->addKnob ("THRESH", ParamIDs::gateThreshold);
    gatePedal->addKnob ("TIGHT", ParamIDs::gateTight);
    gatePedal->addKnob ("RANGE", ParamIDs::gateRange);
    gatePedal->setGateLedSource ([this] { return proc.isGateOpen(); });
    addAndMakeVisible (*gatePedal);

    boostPedal = makePedal ({ "TIGHT BOOST", juce::Colour (0xff322818), juce::Colour (0xffFFC14D), ParamIDs::boostBypass, true });
    boostPedal->addKnob ("DRIVE", ParamIDs::boostDrive);
    boostPedal->addKnob ("TIGHT", ParamIDs::boostTight);
    boostPedal->addKnob ("BITE", ParamIDs::boostBite);
    boostPedal->addKnob ("LEVEL", ParamIDs::boostLevel);
    addAndMakeVisible (*boostPedal);

    octPedal = makePedal ({ "SUB / OCTAVE", juce::Colour (0xff261e34), juce::Colour (0xffC084FC), ParamIDs::octBypass, true });
    octPedal->addKnob ("SUB -1", ParamIDs::octSub);
    octPedal->addKnob ("OCT +1", ParamIDs::octUp);
    octPedal->addKnob ("SUB FILT", ParamIDs::octSubFilter);
    octPedal->addKnob ("BLEND", ParamIDs::octBlend);
    addAndMakeVisible (*octPedal);

    dirtPedal = makePedal ({ "HEAVY DIRT", juce::Colour (0xff341818), juce::Colour (0xffFF4D4D), ParamIDs::dirtBypass, true });
    dirtPedal->addChoice (ParamIDs::dirtVoicing);
    dirtPedal->addKnob ("GAIN", ParamIDs::dirtGain);
    dirtPedal->addKnob ("TONE", ParamIDs::dirtTone);
    dirtPedal->addKnob ("CONTOUR", ParamIDs::dirtContour);
    dirtPedal->addKnob ("BLEND", ParamIDs::dirtBlend);
    dirtPedal->addKnob ("LEVEL", ParamIDs::dirtLevel);
    addAndMakeVisible (*dirtPedal);

    dblPedal = makePedal ({ "STEREO DOUBLER", juce::Colour (0xff173033), juce::Colour (0xff2EE6D6), ParamIDs::dblBypass, true });
    dblPedal->addKnob ("SPREAD", ParamIDs::dblSpread);
    dblPedal->addKnob ("DETUNE", ParamIDs::dblDetune);
    dblPedal->addKnob ("TILT", ParamIDs::dblTilt);
    dblPedal->addKnob ("WIDTH", ParamIDs::dblWidth);
    dblPedal->addKnob ("MONO LOW", ParamIDs::dblMonoLow);
    addAndMakeVisible (*dblPedal);

    cabPedal = makePedal ({ "CAB SIM", juce::Colour (0xff2a2622), juce::Colour (0xffE8A05A), ParamIDs::cabBypass, true });
    cabPedal->addChoice (ParamIDs::cabType);
    cabPedal->addKnob ("THUMP", ParamIDs::cabThump);
    cabPedal->addKnob ("AIR", ParamIDs::cabAir);
    addAndMakeVisible (*cabPedal);

    eqTitle.setText ("SCULPT EQ", juce::dontSendNotification);
    eqTitle.setJustificationType (juce::Justification::centred);
    eqTitle.setColour (juce::Label::textColourId, juce::Colours::white);
    eqTitle.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (eqTitle);

    addAndMakeVisible (eqBypassBtn);
    addAndMakeVisible (eqFlatBtn);
    eqBypassBtn.setClickingTogglesState (true);
    eqBypassBtn.onClick = [this]
    {
        if (auto* param = proc.apvts.getParameter (ParamIDs::eqBypass))
            param->setValueNotifyingHost (eqBypassBtn.getToggleState() ? 0.0f : 1.0f);
    };
    eqFlatBtn.onClick = [this] { proc.flattenEq(); };

    const juce::StringArray eqIds = graphicEqParamIDs();
    const juce::StringArray eqNames { "80", "160", "400", "1k", "2.5k", "5k", "10k" };
    for (int i = 0; i < 7; ++i)
    {
        auto* s = eqSliders.add (new juce::Slider (juce::Slider::LinearVertical, juce::Slider::NoTextBox));
        s->setColour (juce::Slider::thumbColourId, juce::Colour (0xff9ad0ff));
        addAndMakeVisible (s);
        eqAtts.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, eqIds[i], *s));

        auto* lab = eqLabels.add (new juce::Label ({}, eqNames[i]));
        lab->setJustificationType (juce::Justification::centred);
        lab->setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.85f));
        lab->setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
        addAndMakeVisible (lab);
    }

    limTitle.setText ("LIMITER", juce::dontSendNotification);
    limTitle.setJustificationType (juce::Justification::centred);
    limTitle.setColour (juce::Label::textColourId, juce::Colours::white);
    limTitle.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (limTitle);
    addAndMakeVisible (limitBtn);
    limitBtn.setClickingTogglesState (true);
    limitBtn.onClick = [this]
    {
        if (auto* param = proc.apvts.getParameter (ParamIDs::limitOn))
            param->setValueNotifyingHost (limitBtn.getToggleState() ? 1.0f : 0.0f);
    };
    addAndMakeVisible (ceilingKnob);
    ceilAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ParamIDs::limitCeiling, ceilingKnob.slider);

    grLabel.setJustificationType (juce::Justification::centred);
    grLabel.setColour (juce::Label::textColourId, juce::Colour (0xffff8a4d));
    grLabel.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
    addAndMakeVisible (grLabel);

    rebuildPresetBox();
    setResizable (true, true);
    setResizeLimits (1180, 660, 1680, 920);
    setSize (kEditorW, kEditorH);
    startTimerHz (20);
}

RiffFattenatorEditor::~RiffFattenatorEditor()
{
    setLookAndFeel (nullptr);
}

void RiffFattenatorEditor::paintDeck (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    juce::ColourGradient bg (juce::Colour (0xff2a2d31), 0, 0, juce::Colour (0xff141618), 0, r.getHeight(), false);
    g.setGradientFill (bg);
    g.fillAll();

    g.setColour (juce::Colours::white.withAlpha (0.025f));
    for (int y = 0; y < getHeight(); y += 3)
        g.drawHorizontalLine (y, 0.0f, (float) getWidth());

    g.setColour (juce::Colour (0xff0e1012));
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (juce::Colour (0xfff0c14d).withAlpha (0.7f));
    g.fillRect (0, 54, getWidth(), 2);
}

void RiffFattenatorEditor::paint (juce::Graphics& g)
{
    paintDeck (g);
}

void RiffFattenatorEditor::resized()
{
    auto r = getLocalBounds();
    auto header = r.removeFromTop (56).reduced (10, 8);

    brand.setBounds (header.removeFromLeft (210));
    vendor.setBounds (header.removeFromLeft (70));
    mixKnob.setBounds (header.removeFromRight (58).withTrimmedTop (-4).withHeight (48));
    header.removeFromRight (8);
    loadBtn.setBounds (header.removeFromRight (58).reduced (2, 6));
    saveBtn.setBounds (header.removeFromRight (58).reduced (2, 6));
    nextBtn.setBounds (header.removeFromRight (28).reduced (1, 6));
    presetBox.setBounds (header.removeFromRight (250).reduced (2, 6));
    prevBtn.setBounds (header.removeFromRight (28).reduced (1, 6));

    r.reduce (8, 8);
    auto left = r.removeFromLeft (72);
    inputMeter.setBounds (left.removeFromTop (left.getHeight() - 86));
    inputTrim.setBounds (left.reduced (4, 2));

    auto right = r.removeFromRight (286);
    auto eqArea = right.removeFromTop ((int) (right.getHeight() * 0.50f));
    eqTitle.setBounds (eqArea.removeFromTop (18));
    auto eqBtns = eqArea.removeFromTop (24);
    eqBypassBtn.setBounds (eqBtns.removeFromLeft (eqBtns.getWidth() / 2).reduced (3, 1));
    eqFlatBtn.setBounds (eqBtns.reduced (3, 1));
    auto eqLabelsRow = eqArea.removeFromBottom (16);
    const int bandW = juce::jmax (1, eqArea.getWidth() / 7);
    for (int i = 0; i < eqSliders.size(); ++i)
    {
        eqSliders[i]->setBounds (eqArea.getX() + i * bandW, eqArea.getY(), bandW, eqArea.getHeight());
        eqLabels[i]->setBounds (eqLabelsRow.getX() + i * bandW, eqLabelsRow.getY(), bandW, eqLabelsRow.getHeight());
    }

    auto lower = right;
    auto outArea = lower.removeFromRight (86);
    outputMeter.setBounds (outArea.removeFromTop (outArea.getHeight() - 86));
    outputTrim.setBounds (outArea.reduced (4, 2));

    auto limArea = lower.reduced (6, 4);
    limTitle.setBounds (limArea.removeFromTop (18));
    limitBtn.setBounds (limArea.removeFromTop (24).reduced (22, 1));
    grLabel.setBounds (limArea.removeFromBottom (18));
    ceilingKnob.setBounds (limArea.withSizeKeepingCentre (juce::jmin (88, limArea.getWidth()),
                                                          juce::jmin (100, limArea.getHeight())));

    const int gap = 6;
    const int pedalW = (r.getWidth() - gap * 5) / 6;
    StompPedal* pedals[] = { gatePedal.get(), boostPedal.get(), octPedal.get(), dirtPedal.get(), dblPedal.get(), cabPedal.get() };
    for (int i = 0; i < 6; ++i)
        if (pedals[i] != nullptr)
            pedals[i]->setBounds (r.getX() + i * (pedalW + gap), r.getY(), pedalW, r.getHeight());
}

void RiffFattenatorEditor::timerCallback()
{
    const bool eqOn = proc.apvts.getRawParameterValue (ParamIDs::eqBypass)->load() < 0.5f;
    eqBypassBtn.setToggleState (eqOn, juce::dontSendNotification);
    eqBypassBtn.setButtonText (eqOn ? "EQ" : "EQ OFF");

    const bool limOn = proc.apvts.getRawParameterValue (ParamIDs::limitOn)->load() >= 0.5f;
    limitBtn.setToggleState (limOn, juce::dontSendNotification);
    grLabel.setText ("GR  " + juce::String (proc.getLimiterGrDb(), 1) + " dB", juce::dontSendNotification);

    if (presetBox.getText() != proc.presets.getCurrentPresetName() && ! presetBox.isPopupActive())
        rebuildPresetBox();
}

void RiffFattenatorEditor::rebuildPresetBox()
{
    presetBox.clear (juce::dontSendNotification);
    int id = 1;
    juce::String lastCat;
    for (auto& p : proc.presets.getFactoryPresets())
    {
        if (p.category != lastCat)
        {
            presetBox.addSectionHeading (p.category);
            lastCat = p.category;
        }
        presetBox.addItem (p.name, id++);
    }

    proc.presets.refreshUserPresets();
    auto user = proc.presets.getUserPresetNames();
    if (! user.isEmpty())
    {
        presetBox.addSectionHeading ("User Presets");
        for (auto& n : user)
            presetBox.addItem (n, id++);
    }

    const int idx = proc.presets.getAllPresetNames().indexOf (proc.presets.getCurrentPresetName());
    if (idx >= 0)
        presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    else
        presetBox.setText (proc.presets.getCurrentPresetName(), juce::dontSendNotification);
}

void RiffFattenatorEditor::applyPresetSelection()
{
    const int id = presetBox.getSelectedId();
    if (id <= 0)
        return;

    const int index = id - 1;
    if (index < proc.presets.getNumFactory())
        proc.presets.applyFactoryPreset (index);
    else
    {
        proc.presets.refreshUserPresets();
        auto names = proc.presets.getUserPresetNames();
        const int u = index - proc.presets.getNumFactory();
        if (juce::isPositiveAndBelow (u, names.size()))
        {
            auto file = proc.presets.getUserPresetDirectory().getChildFile (names[u] + ".rfpreset");
            proc.presets.loadUserPreset (file);
        }
    }
}

void RiffFattenatorEditor::savePresetClicked()
{
    chooser = std::make_shared<juce::FileChooser> ("Save Riff Fattenator Preset",
                                                   proc.presets.getUserPresetDirectory().getChildFile ("My Riff.rfpreset"),
                                                   "*.rfpreset");
    constexpr auto chooserFlags = juce::FileBrowserComponent::saveMode
                                | juce::FileBrowserComponent::canSelectFiles
                                | juce::FileBrowserComponent::warnAboutOverwriting;
    chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file != juce::File{})
        {
            if (! file.hasFileExtension (".rfpreset"))
                file = file.withFileExtension (".rfpreset");
            proc.presets.saveUserPreset (file);
            rebuildPresetBox();
        }
        chooser.reset();
    });
}

void RiffFattenatorEditor::loadPresetClicked()
{
    chooser = std::make_shared<juce::FileChooser> ("Load Riff Fattenator Preset",
                                                   proc.presets.getUserPresetDirectory(),
                                                   "*.rfpreset");
    constexpr auto chooserFlags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    chooser->launchAsync (chooserFlags, [this] (const juce::FileChooser& fc)
    {
        auto file = fc.getResult();
        if (file.existsAsFile())
        {
            proc.presets.loadUserPreset (file);
            rebuildPresetBox();
        }
        chooser.reset();
    });
}
