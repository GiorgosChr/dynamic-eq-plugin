#include "Editor.h"
using namespace pc;

DynamicEqEditor::DynamicEqEditor (DynamicEqProcessor& p)
    : EditorBase (p, 1060, 620, 940, 480),
      graph (p, DynamicEqProcessor::numBands, DynamicEqProcessor::bandIds(), DynamicEqProcessor::filterTypes()),
      type (p, "type1"), place (p, "place1"), freq (p, "freq1", "Frequency"), gain (p, "gain1", "Gain"), q (p, "q1", "Q"),
      range (p, "range1", "Range"), threshold (p, "thr1", "Threshold"), ratio (p, "ratio1", "Ratio"), attack (p, "attack1", "Attack"), release (p, "release1", "Release"),
      output (p, "output", "Output"), external (p, "external", "External sidechain")
{
    for (auto* c : std::initializer_list<juce::Component*> { &graph, &title, &type, &place, &freq, &gain, &q, &range, &threshold, &ratio, &attack, &release, &output, &remove, &external })
        addAndMakeVisible (c);
    title.setFont (theme::font (14.0f, true));
    range.slider.setTooltip ("How far the gain may move when the band's level exceeds the threshold: negative cuts, positive boosts");
    remove.onClick = [this] { graph.removeBand (graph.selected); };
    graph.dynamicGain = [&p] (int i) { return (double) p.live[(size_t) i].load(); };
    graph.onSelect = [this] (int i) { bandSelected (i); };
    bandSelected (graph.selected);
    open();
}

void DynamicEqEditor::bandSelected (int i)
{
    if (i == bound) return;
    bound = i;
    if (i < 0)
    {
        title.setText ("No band selected", juce::dontSendNotification);
        title.setColour (juce::Label::textColourId, theme::textDim);
        return;
    }
    const juce::String n (i + 1);
    type.bind ("type" + n); place.bind ("place" + n);
    const std::pair<Knob*, const char*> knobs[] { { &freq, "freq" }, { &gain, "gain" }, { &q, "q" }, { &range, "range" }, { &threshold, "thr" }, { &ratio, "ratio" }, { &attack, "attack" }, { &release, "release" } };
    for (auto [k, id] : knobs) { k->bind (id + n); k->setColour (theme::band (i)); }
    title.setText ("Band " + n, juce::dontSendNotification);
    title.setColour (juce::Label::textColourId, theme::band (i));
}

void DynamicEqEditor::refresh()
{
    if (graph.selected >= 0 && ! graph.isOn (graph.selected)) graph.select (-1);
    const auto on = graph.selected >= 0;
    const auto hasGain = on && EqGraph::hasGain (graph.spec (graph.selected).type);
    for (auto* c : std::initializer_list<juce::Component*> { &type, &place, &freq, &q, &remove }) c->setEnabled (on);
    for (auto* c : { &gain, &range, &threshold, &ratio, &attack, &release }) c->setEnabled (hasGain);
    graph.refresh();
}

void DynamicEqEditor::layoutBody (juce::Rectangle<int> r)
{
    auto strip = r.removeFromBottom (112).withTrimmedTop (10);
    graph.setBounds (r);
    auto left = strip.removeFromLeft (118);
    title.setBounds (left.removeFromTop (24));
    type.setBounds (left.removeFromTop (27));
    place.setBounds (left.removeFromTop (27));
    remove.setBounds (left.removeFromTop (24).reduced (0, 1));
    strip.removeFromLeft (10);
    layoutRow (strip, { &freq, &gain, &q, &range, &threshold, &ratio, &attack, &release, &output }, 2);
}

void DynamicEqEditor::layoutFooter (juce::Rectangle<int> r) { external.setBounds (r.removeFromLeft (150)); }
