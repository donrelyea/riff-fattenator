#include "../Source/PluginProcessor.h"
#include "../Source/Parameters.h"
#include "../Source/Presets.h"
#include "../Source/UserPresets.h"

#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
int gFails = 0;

void expect (bool cond, const juce::String& msg)
{
    if (! cond)
    {
        std::cerr << "FAIL: " << msg << std::endl;
        ++gFails;
    }
    else
    {
        std::cout << "PASS: " << msg << std::endl;
    }
}

bool bufferFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i)))
                return false;
    return true;
}

bool bufferBounded (const juce::AudioBuffer<float>& b, float limit = 4.0f)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        if (b.getMagnitude (c, 0, b.getNumSamples()) > limit)
            return false;
    return true;
}

void fillSine (juce::AudioBuffer<float>& b, double sr, float hz, float amp)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float s = amp * std::sin (2.0f * juce::MathConstants<float>::pi * hz * static_cast<float> (i) / static_cast<float> (sr));
        for (int c = 0; c < b.getNumChannels(); ++c)
            b.setSample (c, i, s);
    }
}

void fillSilence (juce::AudioBuffer<float>& b)
{
    b.clear();
}

void setParam (RiffFattenatorProcessor& proc, const juce::String& id, float denorm)
{
    if (auto* p = proc.apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (denorm));
}

float maxAbs (const juce::AudioBuffer<float>& b)
{
    float m = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        m = std::max (m, b.getMagnitude (c, 0, b.getNumSamples()));
    return m;
}

float rms (const juce::AudioBuffer<float>& b)
{
    double acc = 0.0;
    int n = 0;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
        {
            const float s = b.getSample (c, i);
            acc += static_cast<double> (s) * static_cast<double> (s);
            ++n;
        }
    return n > 0 ? static_cast<float> (std::sqrt (acc / static_cast<double> (n))) : 0.0f;
}

float stereoDiff (const juce::AudioBuffer<float>& b)
{
    if (b.getNumChannels() < 2)
        return 0.0f;
    float d = 0.0f;
    for (int i = 0; i < b.getNumSamples(); ++i)
        d += std::abs (b.getSample (0, i) - b.getSample (1, i));
    return d / static_cast<float> (std::max (1, b.getNumSamples()));
}

juce::File chooseSnapshotFile (int argc, char* argv[])
{
    if (argc > 1 && juce::String (argv[1]).isNotEmpty())
        return juce::File (juce::String (argv[1]));

    if (auto* env = std::getenv ("RIFF_FATTENATOR_SNAPSHOT_PATH"))
    {
        const juce::String path (env);
        if (path.isNotEmpty())
            return juce::File (path);
    }

    const juce::File artifacts ("/opt/cursor/artifacts");
    if (artifacts.isDirectory() && artifacts.hasWriteAccess())
        return artifacts.getChildFile ("riff-fattenator-ui.png");

    return juce::File::getSpecialLocation (juce::File::tempDirectory)
        .getChildFile ("riff-fattenator-ui.png");
}

float correlation (const juce::AudioBuffer<float>& b)
{
    if (b.getNumChannels() < 2)
        return 1.0f;
    double num = 0, dl = 0, dr = 0;
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double l = b.getSample (0, i);
        const double r = b.getSample (1, i);
        num += l * r;
        dl += l * l;
        dr += r * r;
    }
    const double den = std::sqrt (dl * dr);
    return den > 1.0e-12 ? static_cast<float> (num / den) : 1.0f;
}

void processBlocks (RiffFattenatorProcessor& proc, juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi,
                    double sr, float hz, float amp, int blocks)
{
    for (int i = 0; i < blocks; ++i)
    {
        fillSine (buf, sr, hz, amp);
        proc.processBlock (buf, midi);
    }
}
} // namespace

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    juce::ignoreUnused (argc, argv);

    RiffFattenatorProcessor proc;
    proc.prepareToPlay (48000.0, 512);
    juce::MidiBuffer midi;

    auto isolate = [&]
    {
        rf::resetToDefaults (proc.apvts);
        setParam (proc, rf::ParameterIds::gateOn, 0.0f);
        setParam (proc, rf::ParameterIds::boostOn, 0.0f);
        setParam (proc, rf::ParameterIds::subOn, 0.0f);
        setParam (proc, rf::ParameterIds::dirtOn, 0.0f);
        setParam (proc, rf::ParameterIds::dblOn, 0.0f);
        setParam (proc, rf::ParameterIds::cabOn, 0.0f);
        setParam (proc, rf::ParameterIds::eqOn, 0.0f);
        setParam (proc, rf::ParameterIds::limiterOn, 0.0f);
        setParam (proc, rf::ParameterIds::mix, 100.0f);
    };

    for (int v = 0; v < rf::kNumDirtVoicings; ++v)
    {
        isolate();
        setParam (proc, rf::ParameterIds::dirtOn, 1.0f);
        setParam (proc, rf::ParameterIds::dirtVoicing, static_cast<float> (v));
        setParam (proc, rf::ParameterIds::dirtGain, 80.0f);
        juce::AudioBuffer<float> buf (2, 512);
        processBlocks (proc, buf, midi, 48000.0, 110.0f, 0.35f, 8);
        expect (bufferFinite (buf) && bufferBounded (buf),
                juce::String ("dirt voicing finite: ") + rf::kDirtVoicingNames[static_cast<size_t> (v)]);
    }

    for (int c = 0; c < rf::kNumCabTypes; ++c)
    {
        isolate();
        setParam (proc, rf::ParameterIds::cabOn, 1.0f);
        setParam (proc, rf::ParameterIds::cabType, static_cast<float> (c));
        juce::AudioBuffer<float> buf (2, 512);
        processBlocks (proc, buf, midi, 48000.0, 146.0f, 0.3f, 6);
        expect (bufferFinite (buf) && bufferBounded (buf),
                juce::String ("cab mode finite: ") + rf::kCabTypeNames[static_cast<size_t> (c)]);
    }

    expect (proc.getNumFactoryPresets() >= 24, "factory preset bank has at least 24 entries");
    for (int i = 0; i < proc.getNumFactoryPresets(); ++i)
    {
        proc.loadFactoryPreset (i);
        juce::AudioBuffer<float> buf (2, 256);
        bool ok = true;
        for (int b = 0; b < 6; ++b)
        {
            fillSine (buf, 48000.0, 98.0f, 0.28f);
            proc.processBlock (buf, midi);
            ok = ok && bufferFinite (buf) && bufferBounded (buf);
        }
        expect (ok, juce::String ("preset finite/bounded: ") + proc.getProgramName (i));
    }

    isolate();
    setParam (proc, rf::ParameterIds::gateOn, 1.0f);
    setParam (proc, rf::ParameterIds::gateThreshold, -20.0f);
    setParam (proc, rf::ParameterIds::gateRange, 100.0f);
    setParam (proc, rf::ParameterIds::gateTight, 90.0f);
    juce::AudioBuffer<float> silent (2, 512);
    for (int i = 0; i < 16; ++i)
    {
        fillSilence (silent);
        proc.processBlock (silent, midi);
    }
    expect (rms (silent) < 0.002f, "gate attenuates silence");

    isolate();
    setParam (proc, rf::ParameterIds::gateOn, 1.0f);
    setParam (proc, rf::ParameterIds::gateThreshold, -50.0f);
    juce::AudioBuffer<float> openBuf (2, 512);
    processBlocks (proc, openBuf, midi, 48000.0, 220.0f, 0.4f, 10);
    expect (rms (openBuf) > 0.05f, "gate passes signal above threshold");

    isolate();
    setParam (proc, rf::ParameterIds::dblOn, 1.0f);
    setParam (proc, rf::ParameterIds::dblSpread, 18.0f);
    setParam (proc, rf::ParameterIds::dblDetune, 12.0f);
    setParam (proc, rf::ParameterIds::dblWidth, 100.0f);
    setParam (proc, rf::ParameterIds::dblTilt, 70.0f);
    setParam (proc, rf::ParameterIds::dblMonoLow, 180.0f);
    juce::AudioBuffer<float> wide (2, 512);
    processBlocks (proc, wide, midi, 48000.0, 440.0f, 0.3f, 12);
    expect (stereoDiff (wide) > 0.002f, "stereo doubler produces L/R width");

    isolate();
    setParam (proc, rf::ParameterIds::dblOn, 1.0f);
    setParam (proc, rf::ParameterIds::dblSpread, 20.0f);
    setParam (proc, rf::ParameterIds::dblWidth, 100.0f);
    setParam (proc, rf::ParameterIds::dblMonoLow, 220.0f);
    juce::AudioBuffer<float> bass (2, 512);
    processBlocks (proc, bass, midi, 48000.0, 55.0f, 0.35f, 16);
    expect (correlation (bass) > 0.92f, "mono-low keeps sub-bass coherent");

    isolate();
    setParam (proc, rf::ParameterIds::cabOn, 1.0f);
    setParam (proc, rf::ParameterIds::cabType, 0.0f);
    juce::AudioBuffer<float> cabOn (2, 512);
    processBlocks (proc, cabOn, midi, 48000.0, 330.0f, 0.3f, 8);
    isolate();
    setParam (proc, rf::ParameterIds::cabOn, 0.0f);
    juce::AudioBuffer<float> cabOff (2, 512);
    processBlocks (proc, cabOff, midi, 48000.0, 330.0f, 0.3f, 8);
    float cabDelta = 0.0f;
    for (int i = 0; i < cabOn.getNumSamples(); ++i)
        cabDelta += std::abs (cabOn.getSample (0, i) - cabOff.getSample (0, i));
    expect (bufferFinite (cabOff) && rms (cabOff) > 0.05f, "cab bypass still passes audio");
    expect (cabDelta > 0.05f, "cab sim changes tone versus bypass");

    isolate();
    setParam (proc, rf::ParameterIds::eqOn, 1.0f);
    setParam (proc, "eq1k", 12.0f);
    juce::AudioBuffer<float> eqBuf (2, 512);
    fillSine (eqBuf, 48000.0, 1000.0f, 0.15f);
    const float before = maxAbs (eqBuf);
    processBlocks (proc, eqBuf, midi, 48000.0, 1000.0f, 0.15f, 12);
    expect (bufferFinite (eqBuf), "EQ finite");
    expect (maxAbs (eqBuf) > before * 1.4f, "graphic EQ boost raises 1 kHz level");

    isolate();
    setParam (proc, rf::ParameterIds::limiterOn, 1.0f);
    setParam (proc, rf::ParameterIds::limiterCeiling, -6.0f);
    setParam (proc, rf::ParameterIds::outputTrim, 12.0f);
    juce::AudioBuffer<float> limBuf (2, 512);
    float peak = 0.0f;
    for (int i = 0; i < 24; ++i)
    {
        fillSine (limBuf, 48000.0, 180.0f, 0.95f);
        proc.processBlock (limBuf, midi);
        if (i >= 6)
            peak = std::max (peak, maxAbs (limBuf));
    }
    const float ceiling = rf::dbToGain (-6.0f);
    expect (bufferFinite (limBuf), "limiter finite");
    expect (peak <= ceiling + 0.02f, "limiter respects ceiling");

    {
        auto tempDir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("riff-fattenator-preset-test");
        tempDir.deleteRecursively();
        tempDir.createDirectory();
        rf::setUserPresetDirectoryOverride (tempDir);

        proc.loadFactoryPreset (7);
        setParam (proc, rf::ParameterIds::inputTrim, 3.5f);
        setParam (proc, rf::ParameterIds::dirtGain, 77.0f);
        setParam (proc, rf::ParameterIds::dblWidth, 91.0f);
        setParam (proc, rf::ParameterIds::cabOn, 0.0f);
        setParam (proc, "eq5k", -4.5f);

        std::vector<float> saved;
        for (auto* param : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                saved.push_back (rp->getValue());

        auto presetFile = tempDir.getChildFile ("RoundTrip.rfpreset");
        expect (proc.saveUserPreset (presetFile), "user preset saved");
        expect (presetFile.existsAsFile(), "user preset file exists");

        proc.loadFactoryPreset (0);
        expect (proc.loadUserPreset (presetFile), "user preset loaded");

        bool match = true;
        int idx = 0;
        for (auto* param : proc.getParameters())
        {
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
            {
                if (std::abs (rp->getValue() - saved[static_cast<size_t> (idx)]) > 1.0e-4f)
                    match = false;
                ++idx;
            }
        }
        expect (match, "user preset round-trip restores every parameter");
        expect (proc.getUserPresets().size() == 1, "saved user preset appears in scan");

        rf::setUserPresetDirectoryOverride ({});
        tempDir.deleteRecursively();
    }

    juce::MemoryBlock state;
    proc.getStateInformation (state);
    RiffFattenatorProcessor restored;
    restored.setStateInformation (state.getData(), static_cast<int> (state.getSize()));
    expect (restored.apvts.state.isValid(), "state restore valid");

    {
        proc.loadFactoryPreset (1);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        expect (editor != nullptr, "editor created");
        editor->setSize (1520, 760);
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        expect (image.isValid() && image.getWidth() > 0, "UI snapshot valid");

        juce::File out = chooseSnapshotFile (argc, argv);
        out.getParentDirectory().createDirectory();
        out.deleteFile();
        juce::TemporaryFile temp (out);
        {
            juce::FileOutputStream stream (temp.getFile());
            juce::PNGImageFormat png;
            expect (stream.openedOk() && png.writeImageToStream (image, stream), "wrote riff-fattenator-ui.png");
            stream.flush();
        }
        expect (temp.overwriteTargetFileWithTemporary(), "moved UI snapshot into place");
        expect (out.existsAsFile() && out.getSize() > 0, "UI snapshot file exists");
        std::cout << "UI snapshot: " << out.getFullPathName() << std::endl;

        auto localCopy = juce::File::getCurrentWorkingDirectory().getChildFile ("riff-fattenator-ui.png");
        localCopy.deleteFile();
        expect (out.copyFileTo (localCopy), "copied UI snapshot to working directory");
    }

    proc.releaseResources();

    if (gFails > 0)
    {
        std::cerr << gFails << " test(s) failed" << std::endl;
        return 1;
    }

    std::cout << "All tests passed" << std::endl;
    return 0;
}
