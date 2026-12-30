#include "Processor.h"
#include "Editor.h"
using namespace pc;

namespace
{
param::Layout layout()
{
    param::Layout l;
    for (int i = 1; i <= DynamicEqProcessor::numBands; ++i)
    {
        const juce::String n (i), name = "Band " + n + " ";
        l.add (param::toggle ("on" + n, name + "On", false));
        l.add (param::choice ("type" + n, name + "Type", { "Bell", "Low shelf", "High shelf", "Low cut", "High cut" }));
        l.add (param::freq ("freq" + n, name + "Frequency", 1000));
        l.add (param::db ("gain" + n, name + "Gain", -30, 30, 0));
        l.add (param::number ("q" + n, name + "Q", param::logRange (0.1f, 20.0f), 1));
        l.add (param::choice ("place" + n, name + "Placement", { "Stereo", "Left", "Right", "Mid", "Side" }));
        l.add (param::db ("range" + n, name + "Range", -30, 30, -6));
        l.add (param::db ("thr" + n, name + "Threshold", -80, 0, -30));
        l.add (param::number ("ratio" + n, name + "Ratio", param::skewed (1.1f, 20, 4), 4, {}, [] (float v) { return juce::String (v, 1) + ":1"; }));
        l.add (param::ms ("attack" + n, name + "Attack", 0.1f, 200, 15, 10));
        l.add (param::ms ("release" + n, name + "Release", 5, 2000, 150, 120));
    }
    l.add (param::toggle ("external", "External sidechain", false));
    l.add (param::db ("output", "Output", -24, 24, 0));
    return l;
}

using Values = std::vector<std::pair<juce::String, float>>;
Values band (int n, float type, float f, float gain, float q, float range, float thr, float ratio = 4, float attack = 10, float release = 120, float place = 0)
{
    const juce::String s (n);
    return { { "type" + s, type }, { "freq" + s, f }, { "gain" + s, gain }, { "q" + s, q }, { "range" + s, range }, { "thr" + s, thr }, { "ratio" + s, ratio },
             { "attack" + s, attack }, { "release" + s, release }, { "place" + s, place }, { "on" + s, 1 } };
}
Preset preset (const juce::String& name, std::initializer_list<Values> bands)
{
    Preset p { name, {} };
    for (const auto& b : bands) p.values.insert (p.values.end(), b.begin(), b.end());
    return p;
}

std::vector<Preset> presets()
{
    return {
        preset ("Tame harsh vocal", { band (1, 0, 3200, 0, 2.0f, -7, -34, 4, 3, 90), band (2, 0, 7000, 0, 1.6f, -8, -36, 6, 1, 60) }),
        preset ("Palm-mute boom", { band (1, 0, 130, 0, 1.4f, -8, -26, 5, 4, 80) }),
        preset ("Bass, steady lows", { band (1, 1, 90, 1.5f, 0.71f, -6, -24, 4, 15, 160), band (2, 0, 220, 0, 1.2f, -5, -30) }),
        preset ("Cymbal control", { band (1, 2, 7000, 0, 0.71f, -7, -38, 4, 1, 80) }),
        preset ("Kick punch-through", { band (1, 0, 60, 0, 1.2f, 4, -22, 4, 2, 90), band (2, 0, 3800, 0, 1.0f, 4, -36, 4, 1, 50) }),
        preset ("Master, de-mud", { band (1, 0, 260, 0, 0.8f, -3, -28, 2, 30, 250), band (2, 0, 3000, 0, 0.7f, -2.5f, -34, 2, 15, 200) }),
        preset ("Duck mids under vocal (key)", { band (1, 0, 2400, 0, 0.6f, -5, -40, 6, 5, 180), { { "external", 1.0f } } }),
    };
}
}

DynamicEqProcessor::DynamicEqProcessor() : PluginBase ({ "Dynamic EQ", 0xffb79cff, true, presets() }, layout()), external (ref ("external")), output (ref ("output"))
{
    for (int i = 0; i < numBands; ++i)
    {
        const juce::String n (i + 1);
        refs[(size_t) i] = { ref ("on" + n), ref ("type" + n), ref ("freq" + n), ref ("gain" + n), ref ("q" + n), ref ("place" + n), ref ("range" + n), ref ("thr" + n), ref ("ratio" + n), ref ("attack" + n), ref ("release" + n) };
    }
}

EqBand DynamicEqProcessor::band (int index) const
{
    static const auto types = filterTypes();
    const auto& r = refs[(size_t) index];
    EqBand b;
    b.on = r.on.on();
    b.spec = { types.getUnchecked (r.type.index()), r.freq, r.gain, r.q, r.type.index() >= 3 ? 4 : 2 };
    b.place = (Placement) r.place.index();
    b.dynamic = r.type.index() < 3 && std::abs (r.range) > 0.01f;
    b.rangeDb = r.range;
    b.detector.curve = { DynamicsMode::compress, r.thr, r.ratio, 6.0, 60.0 };
    b.detector.attackMs = r.attack;
    b.detector.releaseMs = r.release;
    b.detector.decayMs = 5.0;
    return b;
}

void DynamicEqProcessor::prepare (double sr, int)
{
    engine.prepare (sr);
    for (int i = 0; i < numBands; ++i) engine.set (i, band (i));
    engine.finishSetup();
    gain.prepare (sr);
    gain.snap (dbToGain (output));
}

void DynamicEqProcessor::render (juce::AudioBuffer<double>& audio, const juce::AudioBuffer<double>* side)
{
    for (int i = 0; i < numBands; ++i) engine.set (i, band (i));
    engine.process (audio, external.on() ? side : nullptr);
    for (int i = 0; i < numBands; ++i) live[(size_t) i].store (refs[(size_t) i].on.on() ? (float) engine.dynamicGain (i) : 0.0f, std::memory_order_relaxed);
    gain.set (dbToGain (output));
    for (int i = 0; i < audio.getNumSamples(); ++i)
    {
        const auto g = gain.next();
        for (int ch = 0; ch < audio.getNumChannels(); ++ch) audio.getWritePointer (ch)[i] *= g;
    }
}

juce::AudioProcessorEditor* DynamicEqProcessor::createEditor() { return new DynamicEqEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DynamicEqProcessor(); }
