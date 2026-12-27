#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "AMUI.h"

// The FX page (tab FX): presets, six modules (filter, saturation, compressor, stereo, delay, reverb), each with
// an on/off switch, a live drawing of what it does and its knobs, and the transport with MASTER at the bottom.

namespace ccui {

// Continuous knob (FX and MASTER): orange arc, value under it, name at the bottom.
class FxKnob : public juce::Slider {
public:
    FxKnob();
    juce::String title;
    std::function<juce::String(double)> format;
    bool compact {};   // MASTER: the knob on the left, name and value on the right
    void paint(juce::Graphics&) override;
};

// MASTER: compact knob plus a stereo peak meter.
class MasterKnob final : public FxKnob {
public:
    MasterKnob();
    std::function<float(int)> level;   // peak of channel 0 / 1, linear
    void paint(juce::Graphics&) override;
};

// The on/off switch of a module.
class PowerSwitch final : public juce::Button {
public:
    PowerSwitch() : juce::Button({}) { setClickingTogglesState(true); }
    void paintButton(juce::Graphics&, bool over, bool down) override;
};

class Choice final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::StringArray items;
    int selected {};
    std::function<void(int)> onSelect;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
};
}

class FxPage final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer {
public:
    explicit FxPage(ChordCodeProProcessor&);
    ~FxPage() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void visibilityChanged() override;

    enum Module { filter, saturation, compressor, stereo, delay, reverb, moduleCount };

private:
    void timerCallback() override;
    void syncChoices();
    juce::Rectangle<int> moduleBounds(int) const;
    juce::Rectangle<float> visBounds(int) const;
    void drawVisual(juce::Graphics&, int module, juce::Rectangle<float>, const FxSettings&) const;
    juce::Rectangle<float> presetChip(int) const;
    juce::Rectangle<float> arrow(int side) const;
    juce::Rectangle<float> resetArea() const;
    void setParam(const char* id, float value);

    ChordCodeProProcessor& pro;
    struct Knob { std::unique_ptr<ccui::FxKnob> knob; std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment; int module; };
    std::vector<Knob> knobs;
    std::array<ccui::PowerSwitch, moduleCount> power;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> powerAttachments;
    ccui::Choice satType, delayTime, reverbType, pingPong;
    int hoveredChip { -2 };
    float shownGr {};
    FxSettings shown;
    double shownPlayhead { -2.0 };
public:
    // the transport buttons and the loop bar live in the editor (shared with the main page) and are moved here
    juce::Rectangle<int> transportBounds() const { return { 24, 752, 1552, 116 }; }
};
