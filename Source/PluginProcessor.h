#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/MidiFile.h"
#include "Core/Music.h"
#include "PreviewSynth.h"
#include "DrumMachine.h"
#include "FxChain.h"
#include "Link.h"

// Chord Code 2.0: the loop pattern (2, 4 or 8 bars, up to 16 chords with their own start and length) is the
// centre. It plays on the built-in synth and goes out as MIDI, either on its own (PLAY) or following the
// DAW's timeline (SYNC: position from the host's ppq, so the loop lines up with the bars of the project).
class ChordCodeProProcessor : public juce::AudioProcessor, private juce::Timer {
public:
    ChordCodeProProcessor();
    ~ChordCodeProProcessor() override;

    void prepareToPlay(double, int) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
    ccp::Progression getProgression() const;
    ccp::MidiOptions midiOptions() const;
    // GROOVE on AUTOMÁTICO plays the genre's own groove.
    ccp::MidiRhythm effectiveRhythm() const;
    bool isRhythmAutomatic() const;

    // ---- the loop
    void generate();
    void variation();
    void setBars(int bars);                       // 2, 4 or 8
    void regenerateChord(int);
    std::vector<ccp::Alternative> alternatives(int index) const;
    std::vector<ccp::Chord> allChordChoices(int position) const;
    void replaceChord(int index, const ccp::Chord& chord);   // keeps its place and length
    void setChordShape(int index, int form, int inversion, int octave);
    // Piano roll edits: the notes are kept as played; the name follows them.
    void setChordNotes(int index, std::vector<int> notes);
    // Moves the line between chord `index` and the next one to `beat` (snapped by the editor).
    void moveBoundary(int index, double beat);
    // Removes a chord: its time goes to the chord before (or after, for the first).
    void removeChord(int index);
    // Splits a chord in two halves (the second half is a new chord that leads into the next).
    void splitChord(int index);
    void setKey(int);
    void rebuildForSettings();       // a knob or option changed: same chords (root and base), new colour
    void revoiceForSettings();       // FORMA / RIQUEZA: same chords, new voicing
    void randomize();
    static constexpr int optionCount = 6;   // cadeados: TOM, ESCALA, ESTILO, VIBE, COMPLEXIDADE, TENSÃO
    void toggleOptionLock(int);
    bool isOptionLocked(int) const;
    bool isKeyAutomatic() const;
    bool isScaleAutomatic() const;
    int automaticKey() const { return resolvedKey.load(); }
    ccp::ScaleType automaticScale() const { return (ccp::ScaleType) resolvedScale.load(); }
    void toggleLock(int);
    bool isLocked(int) const;
    bool restoreHistory(int);
    int historySize() const;
    juce::String historyLabel(int) const;

    // ---- playing
    // Renders the loop as it plays to a 24-bit stereo 44.1 kHz WAV that loops seamlessly.
    bool renderWav(juce::MemoryBlock& destination);
    // Transport. PLAY starts at the cue (the selected chord, or where the last play started); STOP while playing
    // goes back to that point, STOP when already stopped goes back to the start of the loop.
    void playSequence();
    void stopPreview();
    void togglePlay() { if (isSequencePlaying()) stopPreview(); else playSequence(); }
    void stopButton();
    // FX page
    FxSettings fxSettings() const;
    void applyFxPreset(int index);
    float fxGainReduction() const { return fx.gainReductionDb(); }
    float meterLevel(int channel) const { return meter[channel & 1].load(); }   // MASTER peak, 0..1+
    // A chord was picked: the cue moves to it, and a loop that is playing jumps there.
    void cueTo(double beat);
    double cuePosition() const { return cueBeat.load(); }
    bool isSequencePlaying() const { return sequenceRunning.load() || hostPlaying.load(); }
    bool isHostDriving() const { return hostPlaying.load(); }
    void restartIfPlaying() { if (sequenceRunning.load()) playSequence(); }
    void audition(int);
    void auditionChord(const ccp::Chord&);
    int activeChord() const { return active.load(); }
    // Where the loop is now, in beats from its start; when stopped, the cue (where PLAY starts).
    double playPosition() const { const double p = position.load(); return p >= 0.0 ? p : cueBeat.load(); }
    double hostBpm() const;
    bool hostHasTempo() const { return hostTempoKnown.load(); }

    // ---- MIDI keyboard
    enum class KeyMode { notes, scaleChords, whiteKeys, count };
    KeyMode keyMode() const { return (KeyMode) (int) *apvts.getRawParameterValue("keyMode"); }
    void armCapture(int slot);
    int armedSlot() const { return captureSlot.load(); }
    bool applyPendingCapture();
    static ccp::Chord chordFromNotes(const ccp::GenerationSettings&, std::vector<int> notes);

    // ---- LINK: the loop, published on a channel (1..4) for Melody Code. 0 = off.
    int linkChannel() const { return (int) *apvts.getRawParameterValue("link"); }
    AudioMakersLink::LinkState linkState() const;
    void publishLinkNow();             // writes now if LINK is on (tests and the header)
    juce::int64 linkWrites() const { return linkWriteCount; }

private:
    void timerCallback() override;
    juce::String linkInstance { juce::Uuid().toString() };
    uint64_t linkSerial { ~0ull };
    int linkLastChannel { 0 };
    double linkLastBpm { 0.0 };
    juce::int64 linkLastWrite {}, linkWriteCount {};

    struct HistoryEntry {
        ccp::Progression progression;
        int rhythm {};
        int velocity { 100 };
    };
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    ccp::GenerationSettings settingsFromParams() const;
    std::array<bool, ccp::maxChords> lockSnapshot() const;
    void publish(const ccp::Progression&, bool addHistory = true);
    void persistProgression();
    bool restoreProgression(double legacyBeatsPerChord, int legacyGroove);
    void setPreviewTimbreIfNeeded();
    void handleKeyboard(const juce::MidiBuffer& incoming, juce::MidiBuffer& out, int numSamples);
    void refreshKeyboardChords();
    void setChoice(const char*, int);
    void rollAutomatic(bool force);
    void retimeLocks(const ccp::Progression& before, const ccp::Progression& after);

    // Audio thread: the loop's notes, rebuilt when the progression or the playing options change.
    void refreshArrangement(const ccp::Progression&, const ccp::MidiOptions&);
    void scheduleLoop(juce::MidiBuffer&, double fromBeat, double toBeat, double samplesPerBeat, int numSamples);
    void releaseAll(juce::MidiBuffer&, int at);
    void trackNotes(const juce::MidiBuffer&);   // which notes this plugin left on (loop, audition, keyboard)

    std::atomic<int> resolvedKey { 9 }, resolvedScale { 1 };
    std::array<std::atomic<bool>, optionCount> optionLocks {};

    ccp::ProgressionGenerator generator;
    // The loop. Written by the UI, read by the audio thread through a try-lock into audioProgression
    // (two quick edits could otherwise overwrite a copy the audio thread was still reading).
    ccp::Progression progression {};
    mutable juce::SpinLock progressionLock;
    ccp::Progression audioProgression {};
    // Every change gets a new serial: identities of edited, restored and regenerated loops can repeat.
    void setProgressionNow(const ccp::Progression& p) { const juce::SpinLock::ScopedLockType l(progressionLock); progression = p; ++progressionSerial; }
    uint64_t progressionSerial {}, audioSerial {};
    std::vector<HistoryEntry> history;
    std::array<std::atomic<bool>, ccp::maxChords> locks {};
    PreviewSynth synth;
    DrumMachine drums;
    FxChain fx;
    float masterGain { 1.0f };
    std::atomic<float> meter[2] {};
    double sr { 44100.0 };
    float outputGain { 0.68f };
    std::atomic<int> command { 0 }, active { -1 }, auditionIndex { 0 };
    std::atomic<bool> sequenceRunning { false }, hostPlaying { false }, hostTempoKnown { false };
    std::atomic<double> position { -1.0 };
    std::atomic<double> cueBeat { 0.0 }, jumpBeat { 0.0 };

    juce::SpinLock auditionLock;
    ccp::Chord pendingAudition;

    // audio thread state
    std::vector<ccp::ArrangedNote> arrangement;
    uint64_t arrangementSerial { ~0ull }, arrangementOptions { ~0ull };
    double arrangementLoop { 16.0 };
    struct Sounding { int note; double offBeat; int channel { 1 }; };
    bool arrangementSplit {};
    std::array<Sounding, 256> sounding {};
    int soundingCount {};
    std::array<std::array<bool, 128>, 2> noteIsOn {};   // channel 1 and 2 (the bass, with SEPARADO)   // every note sent and not yet released, so STOP can release all of them
    double internalBeat {};        // PLAY without the DAW: beats since PLAY
    double lastHostBeat { -1.0e9 };
    bool wasHostPlaying {};
    bool auditioning {};
    int64_t releaseSamples {};
    double auditionBeat {};
    std::vector<ccp::ArrangedNote> auditionNotes;
    int currentTimbre { -1 };

    // Keyboard chord mode (audio thread only).
    std::array<std::array<int, ccp::maxNotes>, 7> keyboardChords {};
    std::array<int, 7> keyboardChordSizes {};
    uint64_t keyboardSettingsHash { ~0ull };
    std::array<std::array<int, ccp::maxNotes>, 128> heldChord {};
    std::array<int, 128> heldChordSize {}, keySounding {};
    int lastKeyMode { 0 };

    // Chord capture: the audio thread collects, the message thread applies.
    std::atomic<int> captureSlot { -1 };
    juce::SpinLock captureLock;
    std::array<int, 16> captureNotes {};
    int captureCount {}, captureDegree { -1 }, captureHeld {};
    bool captureReady {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ChordCodeProProcessor)
};
