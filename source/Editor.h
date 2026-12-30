#pragma once
#include "Processor.h"

class DynamicEqEditor : public pc::EditorBase
{
public:
    explicit DynamicEqEditor (DynamicEqProcessor&);

private:
    void layoutBody (juce::Rectangle<int>) override;
    void layoutFooter (juce::Rectangle<int>) override;
    void refresh() override;
    void bandSelected (int);

    pc::EqGraph graph;
    juce::Label title;
    pc::Choice type, place;
    pc::Knob freq, gain, q, range, threshold, ratio, attack, release, output;
    juce::TextButton remove { "Remove" };
    pc::Toggle external;
    int bound = -2;
};
