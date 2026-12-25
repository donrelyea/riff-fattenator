#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "Parameters.h"

#include <cmath>
#include <iostream>
#include <vector>

namespace
{
    int gFailures = 0;

    void expect (bool cond, const juce::String& msg)
    {
        if (! cond)
        {
            ++gFailures;
            std::cerr << "FAIL: " << msg << std::endl;
        }
        else
        {
            std::cout << "PASS: " << msg << std::endl;
        }
    }

    void setParam (RiffFattenatorProcessor& p, const juce::String& id, float actual)
    {
        if (auto* param = p.apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (actual));
    }

    float getParam (RiffFattenatorProcessor& p, const juce::String& id)
    {
        return p.apvts.getRawParameterValue (id)->load();
    }

    void fillSine (juce::AudioBuffer<float>& buf, double sr, float freq, float amp)
    {
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
                buf.setSample (ch, i, amp * std::sin (2.0 * juce::MathConstants<double>::pi * freq * (double) i / sr));
    }

    void fillNoise (juce::AudioBuffer<float>& buf, float amp, juce::Random& rng)
    {
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
                buf.setSample (ch, i, amp * (rng.nextFloat() * 2.0f - 1.0f));
    }

    bool bufferFiniteBounded (const juce::AudioBuffer<float>& buf, float bound)
    {
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float x = buf.getSample (ch, i);
                if (! std::isfinite (x) || std::abs (x) > bound)
                    return false;
            }
        return true;
    }

    float rms (const juce::AudioBuffer<float>& buf)
    {
        double acc = 0.0;
        int n = 0;
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float x = buf.getSample (ch, i);
                acc += (double) x * (double) x;
                ++n;
            }
        return n > 0 ? (float) std::sqrt (acc / (double) n) : 0.0f;
    }

    float peakAbs (const juce::AudioBuffer<float>& buf)
    {
        float p = 0.0f;
        for (int ch = 0; ch < buf.getNumChannels(); ++ch)
            p = juce::jmax (p, buf.getMagnitude (ch, 0, buf.getNumSamples()));
        return p;
    }

    float correlation (const juce::AudioBuffer<float>& buf)
    {
        if (buf.getNumChannels() < 2)
            return 1.0f;
        double num = 0, dl = 0, dr = 0;
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const double l = buf.getSample (0, i);
            const double r = buf.getSample (1, i);
            num += l * r;
            dl += l * l;
            dr += r * r;
        }
        const double den = std::sqrt (dl * dr);
        return den > 1.0e-12 ? (float) (num / den) : 1.0f;
    }

    void processSeconds (RiffFattenatorProcessor& proc, juce::AudioBuffer<float>& io, double sr, float seconds,
                         float freq, float amp, bool noise = false)
    {
        const int block = 256;
        const int total = (int) (sr * seconds);
        juce::MidiBuffer midi;
        juce::Random rng (0xC0FFEE);
        int done = 0;
        juce::AudioBuffer<float> blockBuf (2, block);

        while (done < total)
        {
            const int n = juce::jmin (block, total - done);
            blockBuf.setSize (2, n, false, false, true);
            if (noise)
                fillNoise (blockBuf, amp, rng);
            else
            {
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < n; ++i)
                    {
                        const double t = (double) (done + i) / sr;
                        blockBuf.setSample (ch, i, amp * std::sin (2.0 * juce::MathConstants<double>::pi * freq * t));
                    }
            }
            proc.processBlock (blockBuf, midi);
            if (done + n >= total - n)
                io.makeCopyOf (blockBuf, true);
            done += n;
        }
    }

    void bypassAllPedals (RiffFattenatorProcessor& p)
    {
        setParam (p, ParamIDs::gateBypass, 1.0f);
        setParam (p, ParamIDs::boostBypass, 1.0f);
        setParam (p, ParamIDs::octBypass, 1.0f);
        setParam (p, ParamIDs::dirtBypass, 1.0f);
        setParam (p, ParamIDs::dblBypass, 1.0f);
        setParam (p, ParamIDs::cabBypass, 1.0f);
        setParam (p, ParamIDs::eqBypass, 1.0f);
        setParam (p, ParamIDs::limitOn, 0.0f);
        setParam (p, ParamIDs::mix, 100.0f);
        setParam (p, ParamIDs::inputTrim, 0.0f);
        setParam (p, ParamIDs::outputTrim, 0.0f);
    }

    juce::File snapshotPath()
    {
        if (auto env = juce::SystemStats::getEnvironmentVariable ("RIFF_UI_SNAPSHOT", {}); env.isNotEmpty())
            return juce::File (env);

        juce::File artifacts ("/opt/cursor/artifacts");
        if (artifacts.isDirectory())
            return artifacts.getChildFile ("riff-fattenator-ui.png");

        return juce::File::getCurrentWorkingDirectory().getChildFile ("riff-fattenator-ui.png");
    }
}

int main (int, char**)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    constexpr double sr = 48000.0;
    constexpr int block = 256;

    // Finite / bounded: every dirt voicing, cab type, and factory preset
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        juce::AudioBuffer<float> out (2, block);

        for (int v = 0; v < 4; ++v)
        {
            bypassAllPedals (proc);
            setParam (proc, ParamIDs::dirtBypass, 0.0f);
            setParam (proc, ParamIDs::dirtVoicing, (float) v);
            setParam (proc, ParamIDs::dirtGain, 80.0f);
            setParam (proc, ParamIDs::limitOn, 1.0f);
            processSeconds (proc, out, sr, 0.15f, 110.0f, 0.4f, true);
            expect (bufferFiniteBounded (out, 4.0f), "Dirt voicing " + juce::String (v) + " finite/bounded");
        }

        for (int c = 0; c < 4; ++c)
        {
            bypassAllPedals (proc);
            setParam (proc, ParamIDs::cabBypass, 0.0f);
            setParam (proc, ParamIDs::cabType, (float) c);
            setParam (proc, ParamIDs::limitOn, 1.0f);
            processSeconds (proc, out, sr, 0.12f, 146.0f, 0.35f);
            expect (bufferFiniteBounded (out, 4.0f), "Cab type " + juce::String (c) + " finite/bounded");
        }

        const int nPresets = proc.presets.getNumFactory();
        expect (nPresets >= 24 && nPresets <= 28, "Factory preset count is 24-28 (got " + juce::String (nPresets) + ")");
        for (int i = 0; i < nPresets; ++i)
        {
            proc.presets.applyFactoryPreset (i);
            processSeconds (proc, out, sr, 0.12f, 98.0f, 0.3f, true);
            expect (bufferFiniteBounded (out, 4.0f), "Preset finite/bounded: " + proc.presets.getFactoryPresets()[(size_t) i].name);
        }
    }

    // Gate: silence attenuates, signal passes
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        bypassAllPedals (proc);
        setParam (proc, ParamIDs::gateBypass, 0.0f);
        setParam (proc, ParamIDs::gateThreshold, -36.0f);
        setParam (proc, ParamIDs::gateTight, 80.0f);
        setParam (proc, ParamIDs::gateRange, 100.0f);
        setParam (proc, ParamIDs::limitOn, 0.0f);

        juce::AudioBuffer<float> out (2, block);
        processSeconds (proc, out, sr, 0.45f, 220.0f, 0.0f);
        expect (rms (out) < 1.0e-4f, "Gate attenuates silence");

        processSeconds (proc, out, sr, 0.25f, 220.0f, 0.35f);
        expect (rms (out) > 0.08f, "Gate passes a hot signal");
        expect (proc.isGateOpen(), "Gate LED reports open on signal");
    }

    // Stereo doubler width + mono-coherent bass
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        bypassAllPedals (proc);
        setParam (proc, ParamIDs::dblBypass, 0.0f);
        setParam (proc, ParamIDs::dblSpread, 18.0f);
        setParam (proc, ParamIDs::dblDetune, 10.0f);
        setParam (proc, ParamIDs::dblTilt, 50.0f);
        setParam (proc, ParamIDs::dblWidth, 100.0f);
        setParam (proc, ParamIDs::dblMonoLow, 160.0f);

        juce::AudioBuffer<float> high (2, block), low (2, block);
        processSeconds (proc, high, sr, 0.35f, 1200.0f, 0.3f);
        const float highCorr = correlation (high);
        float diff = 0.0f;
        for (int i = 0; i < high.getNumSamples(); ++i)
            diff += std::abs (high.getSample (0, i) - high.getSample (1, i));
        diff /= (float) high.getNumSamples();
        expect (diff > 0.01f && highCorr < 0.995f, "Stereo Doubler produces real stereo width");

        processSeconds (proc, low, sr, 0.35f, 60.0f, 0.35f);
        expect (correlation (low) > 0.97f, "Stereo Doubler keeps sub-bass mono-coherent");
    }

    // Cab bypass
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        bypassAllPedals (proc);
        setParam (proc, ParamIDs::cabBypass, 1.0f);
        juce::AudioBuffer<float> bypassed (2, block), engaged (2, block);
        processSeconds (proc, bypassed, sr, 0.2f, 440.0f, 0.25f);

        setParam (proc, ParamIDs::cabBypass, 0.0f);
        setParam (proc, ParamIDs::cabType, 0.0f);
        processSeconds (proc, engaged, sr, 0.2f, 440.0f, 0.25f);

        expect (std::abs (rms (bypassed) - 0.25f / std::sqrt (2.0f)) < 0.08f, "Cab Sim Bypass stays near unity");
        expect (std::abs (rms (engaged) - rms (bypassed)) > 0.01f, "Cab Sim engaged changes the tone");
    }

    // Limiter ceiling
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        bypassAllPedals (proc);
        setParam (proc, ParamIDs::limitOn, 1.0f);
        setParam (proc, ParamIDs::limitCeiling, -6.0f);
        juce::AudioBuffer<float> out (2, block);
        processSeconds (proc, out, sr, 0.25f, 200.0f, 0.95f);
        const float ceiling = juce::Decibels::decibelsToGain (-6.0f);
        expect (peakAbs (out) <= ceiling + 0.01f, "Limiter respects ceiling");
        expect (proc.getLimiterGrDb() > 0.2f, "Limiter reports gain reduction");
    }

    // Graphic EQ boost
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        bypassAllPedals (proc);
        setParam (proc, ParamIDs::eqBypass, 1.0f);
        juce::AudioBuffer<float> flat (2, block), boosted (2, block);
        processSeconds (proc, flat, sr, 0.25f, 1000.0f, 0.15f);

        setParam (proc, ParamIDs::eqBypass, 0.0f);
        proc.flattenEq();
        setParam (proc, ParamIDs::eq1k, 12.0f);
        processSeconds (proc, boosted, sr, 0.25f, 1000.0f, 0.15f);
        expect (rms (boosted) > rms (flat) * 1.8f, "Graphic EQ 1 kHz boost increases level");
    }

    // User preset save/load round-trip
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        proc.presets.applyFactoryPreset (3);

        setParam (proc, ParamIDs::inputTrim, -7.5f);
        setParam (proc, ParamIDs::dirtGain, 63.0f);
        setParam (proc, ParamIDs::dblWidth, 91.0f);
        setParam (proc, ParamIDs::cabAir, 27.0f);
        setParam (proc, ParamIDs::eq5k, -4.5f);
        setParam (proc, ParamIDs::limitCeiling, -2.2f);
        setParam (proc, ParamIDs::mix, 84.0f);

        std::vector<std::pair<juce::String, float>> before;
        for (auto* param : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (param))
                before.push_back ({ rp->paramID, proc.apvts.getRawParameterValue (rp->paramID)->load() });

        auto file = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("riff-roundtrip.rfpreset");
        expect (proc.presets.saveUserPreset (file), "User preset save succeeds");

        proc.presets.applyDefaults();
        expect (proc.presets.loadUserPreset (file), "User preset load succeeds");

        bool allMatch = true;
        for (auto& kv : before)
        {
            const float after = proc.apvts.getRawParameterValue (kv.first)->load();
            if (std::abs (after - kv.second) > 0.05f)
            {
                allMatch = false;
                std::cerr << "  mismatch " << kv.first << " before=" << kv.second << " after=" << after << std::endl;
            }
        }
        expect (allMatch, "User preset save/load round-trip preserves every parameter");
        file.deleteFile();
    }

    // Offscreen UI snapshot
    {
        RiffFattenatorProcessor proc;
        proc.prepareToPlay (sr, block);
        proc.presets.applyFactoryPreset (0);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        editor->setSize (1320, 720);
        editor->resized();

        juce::Image image (juce::Image::ARGB, editor->getWidth(), editor->getHeight(), true);
        {
            juce::Graphics g (image);
            editor->paintEntireComponent (g, true);
        }

        auto path = snapshotPath();
        path.getParentDirectory().createDirectory();
        juce::FileOutputStream stream (path);
        expect (stream.openedOk(), "Opened UI snapshot path " + path.getFullPathName());
        juce::PNGImageFormat png;
        expect (png.writeImageToStream (image, stream), "Wrote UI snapshot PNG");
        expect (path.existsAsFile() && path.getSize() > 1000, "UI snapshot exists and is non-trivial");

        // Also drop a copy next to the working directory for CI collection
        auto local = juce::File::getCurrentWorkingDirectory().getChildFile ("riff-fattenator-ui.png");
        if (local != path)
            path.copyFileTo (local);
    }

    if (gFailures > 0)
    {
        std::cerr << gFailures << " test(s) failed" << std::endl;
        return 1;
    }

    std::cout << "All tests passed" << std::endl;
    return 0;
}
