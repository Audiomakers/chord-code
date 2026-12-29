#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "LookAndFeel.h"
#include "PluginProcessor.h"
#include "UpdateChecker.h"
#include "License.h"
#include "ModalPanels.h"
#include "AMUI.h"
#include "FxPage.h"

// Chord Code 2.0 window (layout v3): header with the context chips, the loop editor (chord lane + piano
// roll + transport), the chord inspector, five stepped knobs, the action panel and, at the bottom, the
// help strip that explains whatever is under the mouse (no popup tooltips).

namespace ccui {

// Flat button drawn by itself: ghost (outlined), hero (GERAR), round (PLAY), icon (square, header/transport).
class FlatButton final : public juce::Button {
public:
    enum class Style { ghost, hero, round, icon };
    FlatButton(Style s, AMUI::Icon i, juce::String text = {}) : juce::Button(text), style(s), icon(i) {}
    void setIcon(AMUI::Icon i) { if (icon != i) { icon = i; repaint(); } }
    void setOn(bool v) { if (on != v) { on = v; repaint(); } }
    bool isOn() const { return on; }
    void paintButton(juce::Graphics&, bool over, bool down) override;
private:
    Style style;
    AMUI::Icon icon;
    bool on {};
};

// Header chip: overline label, value, chevron (opens a menu) and an optional cadeado.
class ChoiceChip final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String label, value;
    bool lockable {}, locked {};
    std::function<void()> onOpen, onLock;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    juce::Rectangle<float> lockArea() const;
};

// Pill in the header (SYNC · BPM, MIDI OUT).
class Pill final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String text;
    bool on {}, dot {}, live {};
    std::function<void()> onClick;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent& e) override { if (onClick && getLocalBounds().contains(e.getPosition())) onClick(); }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
};

class Segmented final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::StringArray items;
    int selected { -1 };
    std::function<void(int)> onSelect;
    std::vector<juce::String> itemHelp;   // help text per item (optional)
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hovered = -1; repaint(); }
    int hovered { -1 };
};

// Knob with fixed levels: a segmented arc with one dot per level, min / max names, title and the level's name.
class SteppedKnob final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String title, minLabel, maxLabel;
    juce::StringArray levels;
    std::vector<juce::String> levelHelp;
    int value {};
    std::function<void(int)> onChange;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
    juce::String helpText() const;
private:
    juce::Point<float> centre() const { return { getWidth() * 0.5f, 84.0f }; }
    void set(int v);
    int dragStartValue {};
    bool dragged {};
};

// MIDI / WAV tile: drag it into the DAW, or click to save the file.
class DragTile final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String text;
    std::function<void()> dragAction, clickAction;
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override { started = false; }
    void mouseDrag(const juce::MouseEvent& e) override { if (!started && e.getDistanceFromDragStart() > 5 && dragAction) { started = true; dragAction(); } }
    void mouseUp(const juce::MouseEvent& e) override { if (!started && clickAction && getLocalBounds().contains(e.getPosition())) clickAction(); started = false; }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
private:
    bool started {};
};

// Chord lane + piano roll of the loop.
class RollView final : public juce::Component, public juce::TooltipClient {
public:
    ccp::Progression progression;
    int selected {}, armed { -1 };
    std::array<bool, ccp::maxChords> locked {};
    double playhead { -1.0 };
    std::function<void(int)> onSelect, onRegenerate, onLock, onMenu;
    std::function<void(int, double)> onMoveBoundary;
    std::function<void(int, std::vector<int>)> onSetNotes;
    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override { hoverPoint = { -1, -1 }; repaint(); }
    juce::String getTooltip() override;
    static constexpr int keysWidth = 54, rulerHeight = 24, laneTop = 26, laneHeight = 60, rollTop = 94;
    int lowNote { 36 }, highNote { 84 };
    // Shows the notes of the loop with a little room around them (at least three octaves).
    void fitRange();
private:
    float xOf(double beat) const;
    double beatAt(float x) const;
    float yOf(int note) const;
    int noteAt(float y) const;
    juce::Rectangle<float> blockBounds(int i) const;
    juce::Rectangle<float> regenArea(int i) const;
    juce::Rectangle<float> lockArea(int i) const;
    int blockAt(juce::Point<float>) const;
    int boundaryAt(juce::Point<float>) const;
    int chordAtBeat(double) const;
    bool noteHit(juce::Point<float>, int& chord, int& noteIndex) const;
    juce::Point<float> hoverPoint { -1, -1 };
    enum class Drag { none, boundary, note } drag { Drag::none };
    int dragChord { -1 }, dragNote { -1 }, dragPitch {}, dragOriginalPitch {};
};

// Bar with every chord of the loop and the play position.
class OverviewTrack final : public juce::Component, public juce::SettableTooltipClient {
public:
    ccp::Progression progression;
    double playhead { -1.0 };
    int selected {};
    std::function<void(int)> onSelect;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
};

// The text strip at the bottom: what the control under the mouse does.
class HelpStrip final : public juce::Component {
public:
    void setText(const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint(juce::Graphics&) override;
private:
    juce::String text;
};

// "TROCAR POR" row.
class AlternativeRow final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String name, reason;
    std::function<void()> onPick, onListen;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent& e) override { if (onPick && getLocalBounds().contains(e.getPosition())) onPick(); }
    void mouseEnter(const juce::MouseEvent&) override { if (onListen) onListen(); repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
};

// Footer field of the inspector: label, value, arrows (GROOVE, SOM DE PRÉVIA).
class StepField final : public juce::Component, public juce::SettableTooltipClient {
public:
    juce::String label, value;
    std::function<void(int)> onStep;
    std::function<void()> onOpen;
    void paint(juce::Graphics&) override;
    void mouseUp(const juce::MouseEvent&) override;
};
}

class ChordCodeProEditor final : public juce::AudioProcessorEditor, private juce::Timer, private juce::ChangeListener {
public:
    explicit ChordCodeProEditor(ChordCodeProProcessor&);
    ~ChordCodeProEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;   // ESPAÇO: play / stop
    void showFxPage(bool);
    bool ownsKeyboard() const;
    bool menuClosedBySpace();
    void openManual();

private:
    void timerCallback() override;
    void refresh();
    void select(int);
    enum class ExportKind { midi, wav };
    bool exportBytes(ExportKind, std::vector<uint8_t>&);
    void exportDrag(ExportKind);
    void saveFile(ExportKind);
    void showMidiProblem(const juce::String& title, const juce::String& message);
    juce::File writeDragFile(ExportKind, juce::String& error);
    float uiScale() const;
    void applyWindowScale(float scaleOfDefault);
    float panelScaleFor(const juce::Component& panel) const;
    void showHistory();
    void showChoiceMenu(const char* paramId, juce::Component& target, std::function<void()> after);
    void showBlockMenu(int);
    void showSettings();
    void checkForUpdates();
    void showUpdateResult(UpdateChecker::Result);
    void presentPanel(std::unique_ptr<juce::Component>, bool dismissable);
    void checkLicense();
    void showLicense(LicensePanel::Mode);
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void showKeyModeMenu();
    void showLinkMenu();
    void showBeatMenu();
    void setParam(const char* id, int index);
    int param(const char* id) const;
    void stepParam(const char* id, int delta);
    void updateHelp();
    void updateHeader();

    ChordCodeProProcessor& pro;
    ProLookAndFeel laf;
    juce::Component content;

    // header
    ccui::ChoiceChip keyChip, scaleChip, styleChip, moodChip;
    ccui::FlatButton beatButton { ccui::FlatButton::Style::icon, AMUI::Icon::drum },
                     keyboardButton { ccui::FlatButton::Style::icon, AMUI::Icon::piano },
                     historyButton { ccui::FlatButton::Style::icon, AMUI::Icon::history },
                     settingsButton { ccui::FlatButton::Style::icon, AMUI::Icon::gear };
    ccui::Pill syncPill, midiOutPill, linkPill;

    // editor
    ccui::Segmented barsControl, layerControl;
    ccui::RollView roll;
    ccui::FlatButton playButton { ccui::FlatButton::Style::round, AMUI::Icon::play },
                     stopButton { ccui::FlatButton::Style::icon, AMUI::Icon::stop },
                     previewButton { ccui::FlatButton::Style::icon, AMUI::Icon::wav };
    ccui::OverviewTrack overview;
    ccui::MasterKnob masterKnob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> masterAttachment;
    // pages: ACORDES | FX
    ccui::Segmented pageTabs;
    FxPage fxPage { pro };
    bool fxShown {};
    void layoutTransport();

    // inspector
    ccui::Segmented formControl, inversionControl, octaveControl;
    std::array<ccui::AlternativeRow, 4> alternativeRows;
    std::vector<ccp::Alternative> alternatives;
    ccui::StepField grooveField, soundField;

    // knobs and actions
    ccui::SteppedKnob movementKnob, complexityKnob, tensionKnob, richnessKnob, humanizeKnob;
    ccui::FlatButton variationButton { ccui::FlatButton::Style::ghost, AMUI::Icon::variation, juce::String::fromUTF8("VARIAÇÃO") },
                     randomButton { ccui::FlatButton::Style::ghost, AMUI::Icon::dice, juce::String::fromUTF8("ALEATÓRIO") },
                     generateButton { ccui::FlatButton::Style::hero, AMUI::Icon::sparkle, "GERAR" };
    ccui::DragTile midiTile, wavTile;
    ccui::HelpStrip help;

    juce::ComponentBoundsConstrainer constrainer;
    std::unique_ptr<juce::FileChooser> chooser;
    UpdateChecker updateChecker, backgroundUpdateCheck;
    bool updateAvailable {};
    void setUpdateAvailable(bool);
    juce::SharedResourcePointer<LicenseManager> license;
    ModalOverlay overlay;
    int licenseTicks {};
    int selected {};
    uint64_t shownIdentity { ~0ull }, rangeIdentity { ~0ull };
    int lastActive { -2 };
    bool lastPlaying {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordCodeProEditor)
};
