#pragma once
#include <plugin_core/plugin_core.h>

class DynamicEqProcessor : public pc::PluginBase
{
public:
    static constexpr int numBands = 12;
    static juce::StringArray bandIds() { return { "on", "type", "freq", "gain", "q", "place", "range", "thr", "ratio", "attack", "release" }; }
    static juce::Array<pc::FilterType> filterTypes() { return { pc::FilterType::bell, pc::FilterType::lowShelf, pc::FilterType::highShelf, pc::FilterType::lowCut, pc::FilterType::highCut }; }

    DynamicEqProcessor();
    void prepare (double, int) override;
    void clear() override { engine.reset(); }
    void render (juce::AudioBuffer<double>&, const juce::AudioBuffer<double>*) override;
    int latency() const override { return 0; }
    int maxLatency() const override { return 0; }
    juce::AudioProcessorEditor* createEditor() override;

    pc::EqBand band (int index) const;
    /** Current gain offset of each band in dB, for the display. */
    std::array<std::atomic<float>, numBands> live {};

private:
    struct Refs { pc::ParamRef on, type, freq, gain, q, place, range, thr, ratio, attack, release; };
    std::array<Refs, numBands> refs;
    pc::ParamRef external, output;
    pc::EqEngine<numBands> engine;
    pc::Ramp gain;
};
