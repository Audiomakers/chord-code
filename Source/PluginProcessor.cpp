#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/Genres.h"
#include <cmath>
#include <set>
#include <algorithm>
#include <iterator>

namespace {
juce::String utf(const char* s) { return juce::String::fromUTF8(s); }

template <typename Enum, typename NameFn>
juce::StringArray names(NameFn fn) {
    juce::StringArray result;
    for (int i = 0; i < (int) Enum::count; ++i)
        result.add(utf(fn((Enum) i)));
    return result;
}
constexpr int rhythmAuto = (int) ccp::MidiRhythm::count;   // last GROOVE choice
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordCodeProProcessor::layout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    p.push_back(std::make_unique<juce::AudioParameterChoice>("key", "Tom",
        juce::StringArray { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", utf("AUTOMÁTICO") }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("scale", "Escala", [] { auto a = names<ccp::ScaleType>(ccp::scaleName); a.add(utf("AUTOMÁTICO")); return a; }(), 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("style", "Estilo", names<ccp::Style>(ccp::styleName), (int) ccp::Style::standard));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("mood", "Vibe", names<ccp::Mood>(ccp::moodName), (int) ccp::Mood::standard));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("complexity", "Complexidade", names<ccp::Complexity>(ccp::complexityName), (int) ccp::Complexity::automatic));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("tension", utf("Tensão"), names<ccp::Tension>(ccp::tensionName), (int) ccp::Tension::standard));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("timbre", "Timbre", names<ccp::Timbre>(ccp::timbreName), (int) ccp::Timbre::piano));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("voicing", "Forma", names<ccp::Voicing>(ccp::voicingName), (int) ccp::Voicing::standard));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("rhythm", "Groove", [] {
        juce::StringArray a;
        for (int i = 0; i < (int) ccp::MidiRhythm::count; ++i) a.add(utf(ccp::rhythmName((ccp::MidiRhythm) i)));
        a.add(utf("AUTOMÁTICO"));
        return a; }(), rhythmAuto));
    p.push_back(std::make_unique<juce::AudioParameterInt>("velocity", "Volume", 0, 100, 100));
    p.push_back(std::make_unique<juce::AudioParameterFloat>("previewGain", utf("Volume de prévia"), 0.0f, 1.0f, 0.68f));
    p.push_back(std::make_unique<juce::AudioParameterBool>("bpmSync", "Sync DAW", true));
    {
        juce::StringArray beats;
        for (int i = 0; i < DrumMachine::patternCount; ++i) beats.add(DrumMachine::patternName(i));
        p.push_back(std::make_unique<juce::AudioParameterChoice>("beat", utf("Batida de referência"), beats, 0));
    }
    p.push_back(std::make_unique<juce::AudioParameterChoice>("keyMode", "Teclado MIDI",
        juce::StringArray { "NOTAS", "ACORDES DO TOM", "TECLAS BRANCAS" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterInt>("manualBpm", "BPM manual", 40, 240, 120));
    // 2.0
    p.push_back(std::make_unique<juce::AudioParameterChoice>("movement", "Movimento",
        juce::StringArray { "PARADO", "LEVE", "NORMAL", "MUITO", utf("MÁXIMO") }, 2));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("richness", "Riqueza",
        juce::StringArray { "ENXUTO", "NORMAL", "CHEIO", "ENORME" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("humanize", "Humanizar",
        juce::StringArray { "OFF", "LEVE", utf("MÉDIO"), "SOLTO" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("layer", "Camada",
        juce::StringArray { "TUDO", "ACORDES", "BAIXO", "SEPARADO" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool>("midiOut", "MIDI Out", true));
    p.push_back(std::make_unique<juce::AudioParameterChoice>("link", "Link",
        juce::StringArray { "DESLIGADO", "CANAL 1", "CANAL 2", "CANAL 3", "CANAL 4" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterBool>("previewOn", utf("Som de prévia"), true));
    // FX page and MASTER (27/12)
    const FxSettings dry;
    for (const auto& f : fxParams()) {
        const auto name = juce::String::fromUTF8(f.name);
        if (f.choices != nullptr && juce::String(f.choices) == "") p.push_back(std::make_unique<juce::AudioParameterBool>(f.id, name, false));
        else if (f.choices != nullptr && juce::String(f.choices) == "*") {
            juce::StringArray names;
            for (const auto& preset : FxChain::presets()) names.add(juce::String::fromUTF8(preset.name));
            p.push_back(std::make_unique<juce::AudioParameterChoice>(f.id, name, names, 0));
        } else if (f.choices != nullptr) {
            p.push_back(std::make_unique<juce::AudioParameterChoice>(f.id, name, juce::StringArray::fromTokens(juce::String::fromUTF8(f.choices), "|", ""), (int) (dry.*(f.field))));
        } else {
            juce::NormalisableRange<float> range(f.min, f.max);
            if (f.centre > f.min && f.centre < f.max) range.setSkewForCentre(f.centre);
            const float def = f.field != nullptr ? dry.*(f.field) : 0.0f;
            p.push_back(std::make_unique<juce::AudioParameterFloat>(f.id, name, range, juce::jlimit(f.min, f.max, def)));
        }
    }
    return { p.begin(), p.end() };
}

ChordCodeProProcessor::ChordCodeProProcessor()
    : AudioProcessor(BusesProperties().withOutput(utf("Saída"), juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "ChordCodeProState", layout()), generator() {
    setProgressionNow(generator.generate(settingsFromParams()));
    arrangement.reserve(1024);
    auditionNotes.reserve(64);
    persistProgression();
    startTimer(400);
}

ChordCodeProProcessor::~ChordCodeProProcessor() {
    stopTimer();
    command.store(-1);
    synth.allNotesOff();
}

ccp::GenerationSettings ChordCodeProProcessor::settingsFromParams() const {
    ccp::GenerationSettings s;
    const int keyChoice = (int) *apvts.getRawParameterValue("key");
    const int scaleChoice = (int) *apvts.getRawParameterValue("scale");
    s.key = keyChoice >= 12 ? resolvedKey.load() : keyChoice;
    s.scale = (ccp::ScaleType) (scaleChoice >= (int) ccp::ScaleType::count ? resolvedScale.load() : scaleChoice);
    s.style = (ccp::Style) (int) *apvts.getRawParameterValue("style");
    s.mood = (ccp::Mood) (int) *apvts.getRawParameterValue("mood");
    s.complexity = (ccp::Complexity) (int) *apvts.getRawParameterValue("complexity");
    s.tension = (ccp::Tension) (int) *apvts.getRawParameterValue("tension");
    s.voicing = (ccp::Voicing) (int) *apvts.getRawParameterValue("voicing");
    s.movement = (int) *apvts.getRawParameterValue("movement");
    s.richness = (int) *apvts.getRawParameterValue("richness");
    return s;
}

std::array<bool, ccp::maxChords> ChordCodeProProcessor::lockSnapshot() const {
    std::array<bool, ccp::maxChords> result {};
    for (int i = 0; i < ccp::maxChords; ++i)
        result[(size_t) i] = locks[(size_t) i].load();
    return result;
}

bool ChordCodeProProcessor::isRhythmAutomatic() const { return (int) *apvts.getRawParameterValue("rhythm") >= rhythmAuto; }

ccp::MidiRhythm ChordCodeProProcessor::effectiveRhythm() const {
    const int r = (int) *apvts.getRawParameterValue("rhythm");
    if (r >= rhythmAuto) return ccp::profileFor((ccp::Style) (int) *apvts.getRawParameterValue("style")).groove;
    return (ccp::MidiRhythm) juce::jlimit(0, rhythmAuto - 1, r);
}

ccp::MidiOptions ChordCodeProProcessor::midiOptions() const {
    ccp::MidiOptions options;
    options.bpm = juce::jlimit(40, 240, (int) std::lround(hostBpm()));
    const int volume = juce::jlimit(0, 100, (int) *apvts.getRawParameterValue("velocity"));
    options.velocity = juce::jlimit(1, 127, juce::roundToInt((float) volume * 1.27f));
    options.rhythm = effectiveRhythm();
    options.style = (ccp::Style) (int) *apvts.getRawParameterValue("style");
    options.humanize = juce::jlimit(0, 3, (int) *apvts.getRawParameterValue("humanize"));
    options.swing = ccp::profileFor(options.style).swing;
    options.layer = (ccp::Layer) juce::jlimit(0, (int) ccp::Layer::count - 1, (int) *apvts.getRawParameterValue("layer"));
    return options;
}

void ChordCodeProProcessor::prepareToPlay(double sampleRate, int maximumBlockSize) {
    sr = sampleRate > 1.0 ? sampleRate : 44100.0;
    synth.prepare(sr, maximumBlockSize);
    drums.prepare(sr);
    fx.prepare(sr, maximumBlockSize);
    masterGain = juce::Decibels::decibelsToGain((float) *apvts.getRawParameterValue("master"), -60.0f);
    outputGain = *apvts.getRawParameterValue("previewGain");
    soundingCount = 0;
    sequenceRunning = false;
    command.store(0);
    setPreviewTimbreIfNeeded();
}

void ChordCodeProProcessor::releaseResources() {
    command.store(-1);
    synth.allNotesOff(false);
    soundingCount = 0;
    active.store(-1);
    position.store(-1.0);
}

bool ChordCodeProProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

ccp::Progression ChordCodeProProcessor::getProgression() const {
    const juce::SpinLock::ScopedLockType l(progressionLock);
    return progression;
}

void ChordCodeProProcessor::publish(const ccp::Progression& p, bool addHistory) {
    if (addHistory) {
        const auto old = getProgression();
        if (old.identity != 0 && old.identity != p.identity) {
            HistoryEntry entry;
            entry.progression = old;
            entry.rhythm = (int) *apvts.getRawParameterValue("rhythm");
            entry.velocity = (int) *apvts.getRawParameterValue("velocity");
            history.insert(history.begin(), entry);
            if (history.size() > 12)
                history.resize(12);
        }
    }
    setProgressionNow(p);
    persistProgression();
}

bool ChordCodeProProcessor::isKeyAutomatic() const { return (int) *apvts.getRawParameterValue("key") >= 12; }
bool ChordCodeProProcessor::isScaleAutomatic() const { return (int) *apvts.getRawParameterValue("scale") >= (int) ccp::ScaleType::count; }

// AUTOMÁTICO in TOM / ESCALA: a new tom and a scale that suits the style and the vibe on every GERAR (a locked option keeps its value).
void ChordCodeProProcessor::rollAutomatic(bool force) {
    auto& r = juce::Random::getSystemRandom();
    if (isKeyAutomatic() && (force || !isOptionLocked(0))) resolvedKey.store(r.nextInt(12));
    if (isScaleAutomatic() && (force || !isOptionLocked(1))) {
        using S = ccp::ScaleType;
        const auto mood = (ccp::Mood) (int) *apvts.getRawParameterValue("mood");
        const auto style = (ccp::Style) (int) *apvts.getRawParameterValue("style");
        std::vector<std::pair<S, int>> w { { S::major, 6 }, { S::naturalMinor, 7 }, { S::dorian, 2 }, { S::harmonicMinor, 1 }, { S::mixolydian, 1 }, { S::lydian, 1 } };
        auto add = [&](S sc, int v) { for (auto& x : w) if (x.first == sc) { x.second += v; return; } w.push_back({ sc, v }); };
        switch (mood) {
            case ccp::Mood::dark: case ccp::Mood::tense: case ccp::Mood::aggressive: case ccp::Mood::mysterious:
                add(S::naturalMinor, 6); add(S::harmonicMinor, 5); add(S::phrygian, 4); add(S::major, -6); break;
            case ccp::Mood::melancholic: case ccp::Mood::emotional: case ccp::Mood::nostalgic: add(S::naturalMinor, 6); add(S::dorian, 3); add(S::major, -2); break;
            case ccp::Mood::fun: case ccp::Mood::hopeful: add(S::major, 8); add(S::mixolydian, 2); add(S::naturalMinor, -5); break;
            case ccp::Mood::atmospheric: case ccp::Mood::romantic: add(S::lydian, 3); add(S::dorian, 3); add(S::major, 2); break;
            case ccp::Mood::epic: add(S::naturalMinor, 4); add(S::harmonicMinor, 3); break;
            default: break;
        }
        switch (style) {
            case ccp::Style::trap: case ccp::Style::phonk: add(S::naturalMinor, 6); add(S::harmonicMinor, 4); add(S::phrygian, 3); add(S::major, -5); break;
            case ccp::Style::jazz: case ccp::Style::rnb: case ccp::Style::loFi: case ccp::Style::neoSoul: add(S::dorian, 4); add(S::major, 3); break;
            case ccp::Style::funkBrasileiro: case ccp::Style::latin: case ccp::Style::reggaeton: add(S::naturalMinor, 3); add(S::phrygianDominant, 2); break;
            case ccp::Style::pop: case ccp::Style::house: case ccp::Style::edm: case ccp::Style::afrobeats: add(S::major, 3); break;
            default: break;
        }
        int total = 0; for (auto& x : w) total += juce::jmax(0, x.second);
        int pick = r.nextInt(juce::jmax(1, total));
        for (auto& x : w) { pick -= juce::jmax(0, x.second); if (pick < 0) { resolvedScale.store((int) x.first); break; } }
    }
}

void ChordCodeProProcessor::toggleOptionLock(int i) {
    if (i < 0 || i >= optionCount) return;
    optionLocks[(size_t) i].store(!optionLocks[(size_t) i].load());
    juce::String t; for (auto& l : optionLocks) t << (l.load() ? "1" : "0");
    apvts.state.setProperty("optionLocks", t, nullptr);
}

bool ChordCodeProProcessor::isOptionLocked(int i) const { return i >= 0 && i < optionCount && optionLocks[(size_t) i].load(); }

// Locks follow the chords: after an edit that changes the number of chords, a lock stays on the chord
// that starts at the same beat.
void ChordCodeProProcessor::retimeLocks(const ccp::Progression& before, const ccp::Progression& after) {
    std::array<bool, ccp::maxChords> next {};
    for (int i = 0; i < before.chordCount; ++i)
        if (locks[(size_t) i].load())
            for (int j = 0; j < after.chordCount; ++j)
                if (std::abs(after.chords[(size_t) j].start - before.chords[(size_t) i].start) < 1.0e-6) next[(size_t) j] = true;
    for (int i = 0; i < ccp::maxChords; ++i) locks[(size_t) i].store(next[(size_t) i]);
}

void ChordCodeProProcessor::generate() {
    rollAutomatic(false);
    const auto current = getProgression();
    publish(generator.generate(settingsFromParams(), &current, lockSnapshot(), current.bars));
    restartIfPlaying();   // the loop goes on with the new chords, from the top
}

void ChordCodeProProcessor::variation() {
    auto p = getProgression();
    p.settings = settingsFromParams();
    publish(generator.variation(p, lockSnapshot()));
    restartIfPlaying();
}

void ChordCodeProProcessor::setBars(int bars) {
    const auto p = getProgression();
    bars = bars >= 8 ? 8 : (bars <= 2 ? 2 : 4);
    if (bars == p.bars) return;
    auto q = generator.resize(p, bars);
    retimeLocks(p, q);
    publish(q);
}

void ChordCodeProProcessor::regenerateChord(int i) {
    const auto p = getProgression();
    if (i >= 0 && i < p.chordCount && !isLocked(i))
        publish(generator.regenerateChord(p, i));
}

std::vector<ccp::Alternative> ChordCodeProProcessor::alternatives(int index) const {
    return generator.alternatives(getProgression(), index);
}

std::vector<ccp::Chord> ChordCodeProProcessor::allChordChoices(int position) const {
    const auto progression = getProgression();
    if (position < 0 || position >= progression.chordCount)
        return {};
    const ccp::Chord* previous = position > 0 ? &progression.chords[(size_t) (position - 1)] : nullptr;
    std::vector<ccp::Chord> choices;
    for (int root = 0; root < 12; ++root)
        for (int quality = 0; quality < ccp::chromaticQualityCount; ++quality)
            choices.push_back(ccp::HarmonyEngine::buildChromaticChord(progression.settings, root, quality, previous, position));
    return choices;
}

void ChordCodeProProcessor::replaceChord(int position, const ccp::Chord& selected) {
    auto updated = getProgression();
    if (position < 0 || position >= updated.chordCount)
        return;
    const auto& old = updated.chords[(size_t) position];
    auto c = selected;
    c.start = old.start; c.length = old.length; c.transition = old.transition; c.form = old.form;
    c.inversion = 0; c.octave = 0; c.edited = false;
    const ccp::Chord* previous = position > 0 ? &updated.chords[(size_t) (position - 1)] : nullptr;
    updated.chords[(size_t) position] = ccp::HarmonyEngine::rebuild(updated.settings, c, previous, position);
    ++updated.identity;
    publish(updated);
}

void ChordCodeProProcessor::setChordShape(int index, int form, int inversion, int octave) {
    auto p = getProgression();
    if (index < 0 || index >= p.chordCount) return;
    auto c = p.chords[(size_t) index];
    c.form = juce::jlimit(-1, (int) ccp::Voicing::count - 1, form);
    c.inversion = juce::jlimit(0, 2, inversion);
    c.octave = juce::jlimit(-1, 1, octave);
    c.edited = false;   // a new shape is a new voicing
    const ccp::Chord* previous = index > 0 ? &p.chords[(size_t) (index - 1)] : nullptr;
    p.chords[(size_t) index] = ccp::HarmonyEngine::rebuild(p.settings, c, previous, index);
    ++p.identity;
    publish(p, false);
}

void ChordCodeProProcessor::setChordNotes(int index, std::vector<int> notes) {
    auto p = getProgression();
    if (index < 0 || index >= p.chordCount) return;
    std::sort(notes.begin(), notes.end());
    notes.erase(std::unique(notes.begin(), notes.end()), notes.end());
    notes.erase(std::remove_if(notes.begin(), notes.end(), [](int n) { return n < 0 || n > 127; }), notes.end());
    if (notes.empty()) return;
    if ((int) notes.size() > ccp::maxNotes) notes.resize((size_t) ccp::maxNotes);
    const auto old = p.chords[(size_t) index];
    auto c = chordFromNotes(p.settings, notes);
    // chordFromNotes keeps one note per pitch class: here every note stays as drawn.
    c.noteCount = (int) notes.size();
    for (int i = 0; i < c.noteCount; ++i) c.notes[(size_t) i] = notes[(size_t) i];
    c.start = old.start; c.length = old.length; c.transition = old.transition;
    c.form = old.form; c.velocity = old.velocity; c.edited = true;
    c.function = ccp::HarmonyEngine::functionOf(p.settings, c);
    p.chords[(size_t) index] = c;
    ++p.identity;
    publish(p, false);
}

void ChordCodeProProcessor::moveBoundary(int index, double beat) {
    auto p = getProgression();
    if (index < 0 || index + 1 >= p.chordCount) return;
    auto& a = p.chords[(size_t) index];
    auto& b = p.chords[(size_t) (index + 1)];
    const double end = b.start + b.length;
    beat = juce::jlimit(a.start + 0.5, end - 0.5, beat);
    if (std::abs(beat - b.start) < 1.0e-6) return;
    a.length = beat - a.start;
    b.start = beat;
    b.length = end - beat;
    ++p.identity;
    publish(p, false);
}

void ChordCodeProProcessor::removeChord(int index) {
    const auto before = getProgression();
    auto p = before;
    if (index < 0 || index >= p.chordCount || p.chordCount <= 1) return;
    const auto gone = p.chords[(size_t) index];
    if (index > 0) p.chords[(size_t) (index - 1)].length += gone.length;
    else { p.chords[1].start = 0.0; p.chords[1].length += gone.length; }
    for (int i = index; i + 1 < p.chordCount; ++i) p.chords[(size_t) i] = p.chords[(size_t) (i + 1)];
    --p.chordCount;
    ++p.identity;
    retimeLocks(before, p);
    publish(p);
}

void ChordCodeProProcessor::splitChord(int index) {
    const auto before = getProgression();
    auto p = before;
    if (index < 0 || index >= p.chordCount || p.chordCount >= ccp::maxChords) return;
    const auto c = p.chords[(size_t) index];
    if (c.length < 1.0 - 1.0e-6) return;
    const double half = std::max(0.5, std::round(c.length) / 2.0);
    for (int i = p.chordCount; i > index + 1; --i) p.chords[(size_t) i] = p.chords[(size_t) (i - 1)];
    ++p.chordCount;
    p.chords[(size_t) index].length = half;
    // the new half: a chord that leads into the next one (its dominant, or the next diatonic step)
    const auto& next = p.chords[(size_t) ((index + 2) % p.chordCount)];
    auto lead = ccp::HarmonyEngine::buildChromaticChord(p.settings, next.root + 7, 2, &p.chords[(size_t) index], index + 1);
    lead.start = c.start + half;
    lead.length = c.length - half;
    lead.transition = true;
    p.chords[(size_t) (index + 1)] = lead;
    ++p.identity;
    retimeLocks(before, p);
    publish(p);
}

void ChordCodeProProcessor::auditionChord(const ccp::Chord& chord) {
    {
        const juce::SpinLock::ScopedLockType lock(auditionLock);
        pendingAudition = chord;
    }
    command.store(3, std::memory_order_release);
}

void ChordCodeProProcessor::setKey(int k) {
    if (k >= 12) { rollAutomatic(true); k = resolvedKey.load(); }
    publish(ccp::HarmonyEngine::transpose(getProgression(), juce::jlimit(0, 11, k)));
}

// A knob or option changed: same chords (root and base), new colour. Only GERAR writes new harmony.
void ChordCodeProProcessor::rebuildForSettings() {
    const auto current = getProgression();
    publish(generator.recolor(current, settingsFromParams(), lockSnapshot()), false);
}

void ChordCodeProProcessor::revoiceForSettings() {
    auto p = getProgression();
    const auto s = settingsFromParams();
    p.settings.voicing = s.voicing;
    p.settings.richness = s.richness;
    ccp::HarmonyEngine::revoice(p);
    ++p.identity;
    publish(p, false);
}

void ChordCodeProProcessor::setChoice(const char* id, int value) {
    if (auto* parameter = apvts.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1((float) value));
}

void ChordCodeProProcessor::randomize() {
    auto& r = juce::Random::getSystemRandom();
    if (!isOptionLocked(0) && !isKeyAutomatic()) setChoice("key", r.nextInt(12));
    if (!isOptionLocked(1) && !isScaleAutomatic()) setChoice("scale", r.nextInt((int) ccp::ScaleType::count));
    if (!isOptionLocked(2)) setChoice("style", r.nextInt((int) ccp::Style::count));
    if (!isOptionLocked(3)) setChoice("mood", r.nextInt((int) ccp::Mood::count));
    if (!isOptionLocked(4)) setChoice("complexity", r.nextInt((int) ccp::Complexity::count));
    if (!isOptionLocked(5)) setChoice("tension", r.nextInt((int) ccp::Tension::count));
    generate();
}

void ChordCodeProProcessor::toggleLock(int i) {
    if (i >= 0 && i < ccp::maxChords)
        locks[(size_t) i].store(!locks[(size_t) i].load());
    persistProgression();
}

bool ChordCodeProProcessor::isLocked(int i) const {
    return i >= 0 && i < ccp::maxChords && locks[(size_t) i].load();
}

bool ChordCodeProProcessor::restoreHistory(int index) {
    if (index < 0 || index >= (int) history.size())
        return false;
    auto selected = history[(size_t) index];
    history.erase(history.begin() + index);
    const auto& s = selected.progression.settings;
    if (isKeyAutomatic()) resolvedKey.store(s.key); else setChoice("key", s.key);
    if (isScaleAutomatic()) resolvedScale.store((int) s.scale); else setChoice("scale", (int) s.scale);
    setChoice("style", (int) s.style);
    setChoice("mood", (int) s.mood);
    setChoice("complexity", (int) s.complexity);
    setChoice("tension", (int) s.tension);
    setChoice("voicing", (int) s.voicing);
    setChoice("movement", s.movement);
    setChoice("richness", s.richness);
    setChoice("rhythm", selected.rhythm);
    setChoice("velocity", selected.velocity);
    for (auto& l : locks) l.store(false);
    publish(selected.progression);
    return true;
}

int ChordCodeProProcessor::historySize() const { return (int) history.size(); }

juce::String ChordCodeProProcessor::historyLabel(int index) const {
    if (index < 0 || index >= (int) history.size())
        return {};
    const auto& p = history[(size_t) index].progression;
    juce::String text;
    for (int i = 0; i < p.chordCount; ++i) {
        if (i > 0) text << "  ";
        text << utf(p.chords[(size_t) i].name.c_str());
    }
    return text;
}

double ChordCodeProProcessor::hostBpm() const {
    const bool sync = *apvts.getRawParameterValue("bpmSync") > 0.5f;
    if (sync)
        if (auto* p = getPlayHead())
            if (auto pos = p->getPosition())
                if (auto bpm = pos->getBpm())
                    if (*bpm >= 20.0 && *bpm <= 400.0)
                        return *bpm;
    return (double) *apvts.getRawParameterValue("manualBpm");
}

FxSettings ChordCodeProProcessor::fxSettings() const {
    FxSettings s;
    for (const auto& f : fxParams())
        if (f.field != nullptr) s.*(f.field) = *apvts.getRawParameterValue(f.id);
    return s;
}

void ChordCodeProProcessor::applyFxPreset(int index) {
    const auto& list = FxChain::presets();
    index = juce::jlimit(0, (int) list.size() - 1, index);
    const auto& s = list[(size_t) index].settings;
    for (const auto& f : fxParams())
        if (f.field != nullptr)
            if (auto* parameter = apvts.getParameter(f.id)) parameter->setValueNotifyingHost(parameter->convertTo0to1(s.*(f.field)));
    setChoice("fxPreset", index);
}

void ChordCodeProProcessor::setPreviewTimbreIfNeeded() {
    const int t = (int) *apvts.getRawParameterValue("timbre");
    if (t != currentTimbre) {
        synth.setTimbre((ccp::Timbre) t);
        // stopped: nothing may ring on with the new sound
        if (!sequenceRunning.load() && !hostPlaying.load() && !auditioning) { synth.panic(); fx.reset(); }
        currentTimbre = t;
    }
}

// ---- playing --------------------------------------------------------------------------------

void ChordCodeProProcessor::refreshArrangement(const ccp::Progression& p, const ccp::MidiOptions& o) {
    const uint64_t optionHash = (uint64_t) o.rhythm | ((uint64_t) o.humanize << 8) | ((uint64_t) o.layer << 12)
                              | ((uint64_t) o.velocity << 16) | ((uint64_t) std::llround(o.swing * 100.0) << 24) | ((uint64_t) o.style << 40);
    if (audioSerial == arrangementSerial && optionHash == arrangementOptions) return;
    arrangementSerial = audioSerial;
    arrangementOptions = optionHash;
    arrangement = ccp::arrangeLoop(p, o);
    arrangementSplit = o.layer == ccp::Layer::split;
    arrangementLoop = ccp::loopBeats(p);
}

// Releases every note this plugin left on: the loop's, a chord being auditioned and the keyboard's.
void ChordCodeProProcessor::releaseAll(juce::MidiBuffer& out, int at) {
    for (int ch = 0; ch < 2; ++ch)
        for (int n = 0; n < 128; ++n)
            if (noteIsOn[(size_t) ch][(size_t) n]) { out.addEvent(juce::MidiMessage::noteOff(ch + 1, n), at); noteIsOn[(size_t) ch][(size_t) n] = false; }
    soundingCount = 0;
}

void ChordCodeProProcessor::trackNotes(const juce::MidiBuffer& events) {
    for (const auto m : events) {
        const auto& msg = m.getMessage();
        const auto ch = (size_t) (msg.getChannel() == 2 ? 1 : 0);
        if (msg.isNoteOn()) noteIsOn[ch][(size_t) msg.getNoteNumber()] = true;
        else if (msg.isNoteOff()) noteIsOn[ch][(size_t) msg.getNoteNumber()] = false;
    }
}

// Plays the loop's notes between two points of a timeline that runs on forever (beats); the loop repeats on it.
void ChordCodeProProcessor::scheduleLoop(juce::MidiBuffer& out, double from, double to, double samplesPerBeat, int numSamples) {
    auto offsetOf = [&](double beat) { return juce::jlimit(0, juce::jmax(0, numSamples - 1), (int) std::floor((beat - from) * samplesPerBeat)); };
    // note-offs first, so a note that starts again on the same sample is not cut
    for (int i = 0; i < soundingCount;) {
        if (sounding[(size_t) i].offBeat < to) {
            out.addEvent(juce::MidiMessage::noteOff(sounding[(size_t) i].channel, sounding[(size_t) i].note), offsetOf(sounding[(size_t) i].offBeat));
            sounding[(size_t) i] = sounding[(size_t) --soundingCount];
        } else ++i;
    }
    const double L = juce::jmax(1.0, arrangementLoop);
    const auto firstCycle = (int64_t) std::floor(from / L), lastCycle = (int64_t) std::floor(to / L);
    for (int64_t k = firstCycle; k <= lastCycle; ++k) {
        for (const auto& n : arrangement) {
            const double t = (double) k * L + n.start;
            if (t < from || t >= to) continue;
            const int note = juce::jlimit(0, 127, n.note);
            const int channel = arrangementSplit && n.bass ? 2 : 1;   // SEPARADO: the bass on channel 2
            const int at = offsetOf(t);
            for (int i = 0; i < soundingCount; ++i)
                if (sounding[(size_t) i].note == note && sounding[(size_t) i].channel == channel) {
                    out.addEvent(juce::MidiMessage::noteOff(channel, note), at);
                    sounding[(size_t) i] = sounding[(size_t) --soundingCount];
                    break;
                }
            out.addEvent(juce::MidiMessage::noteOn(channel, note, (juce::uint8) juce::jlimit(1, 127, n.velocity)), at);
            const double off = t + juce::jmax(0.05, n.length);
            if (off < to) out.addEvent(juce::MidiMessage::noteOff(channel, note), juce::jmin(numSamples - 1, offsetOf(off) + 0));
            else if (soundingCount < (int) sounding.size()) sounding[(size_t) soundingCount++] = { note, off, channel };
        }
    }
}

void ChordCodeProProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer& midi) {
    b.clear();
    const int numSamples = b.getNumSamples();
    setPreviewTimbreIfNeeded();
    juce::MidiBuffer events;
    handleKeyboard(midi, events, numSamples);
    const int cmd = command.exchange(0);
    {
        const juce::SpinLock::ScopedTryLockType l(progressionLock);   // never wait on the UI
        if (l.isLocked()) { audioProgression = progression; audioSerial = progressionSerial; }
    }
    const auto& p = audioProgression;
    const auto options = midiOptions();
    refreshArrangement(p, options);
    const double bpm = juce::jlimit(20.0, 400.0, hostBpm());
    const double beatsPerSample = bpm / 60.0 / sr;
    const double samplesPerBeat = 1.0 / beatsPerSample;
    const double L = juce::jmax(1.0, arrangementLoop);

    // Where the DAW is: when SYNC is on and the host plays, its timeline drives the loop.
    bool hostRunning = false;
    double hostBeat = 0.0;
    hostTempoKnown = false;
    if (auto* head = getPlayHead())
        if (auto pos = head->getPosition()) {
            hostTempoKnown = pos->getBpm().hasValue();
            if (*apvts.getRawParameterValue("bpmSync") > 0.5f && pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition()) { hostRunning = true; hostBeat = *ppq; }
        }

    bool hardStop = false;   // STOP: silent within a few milliseconds, tails included
    if (cmd == -1) { sequenceRunning = false; auditioning = false; releaseAll(events, 0); releaseSamples = 0; active.store(-1); hardStop = true; }
    if (cmd == 1 || cmd == 4) {   // 1 play from the cue, 4 jump while playing
        releaseAll(events, 0); sequenceRunning = true; auditioning = false;
        const double L0 = juce::jmax(1.0, ccp::loopBeats(p));
        internalBeat = std::fmod(juce::jmax(0.0, cmd == 1 ? cueBeat.load() : jumpBeat.load()), L0);
    }
    if (cmd == 2 || cmd == 3) {
        // one chord on its own (a block in the lane, or an alternative in TROCAR POR)
        sequenceRunning = false;
        releaseAll(events, 0);
        ccp::Chord chord;
        int index = -1;
        if (cmd == 3) { const juce::SpinLock::ScopedLockType lock(auditionLock); chord = pendingAudition; }
        else { index = juce::jlimit(0, juce::jmax(0, p.chordCount - 1), auditionIndex.load()); chord = p.chords[(size_t) index]; }
        auditionNotes = ccp::arrangeChord(chord, ccp::MidiRhythm::straight, juce::jlimit(1.0, 2.0, chord.length), juce::jmax(0, index), options.velocity);
        ccp::filterLayer(auditionNotes, chord, options.layer);
        auditionBeat = 0.0;
        auditioning = true;
        active.store(index);
    }

    struct Segment { int offset; int count; int64_t position; };
    std::array<Segment, 2> beatSegments {};
    int beatSegmentCount = 0;
    drums.setPattern(juce::jlimit(0, DrumMachine::patternCount - 1, (int) *apvts.getRawParameterValue("beat")));

    if (hostRunning) {
        if (!wasHostPlaying || std::abs(hostBeat - lastHostBeat) > 0.25) releaseAll(events, 0);   // started or jumped
        sequenceRunning = false;
        auditioning = false;
    } else if (wasHostPlaying) {
        releaseAll(events, 0);   // the DAW stopped
        hardStop = true;
        releaseSamples = 0;
        active.store(-1);
    }
    wasHostPlaying = hostRunning;
    hostPlaying = hostRunning;

    const bool running = hostRunning || sequenceRunning.load();
    if (running) {
        const double from = hostRunning ? hostBeat : internalBeat;
        const double to = from + numSamples * beatsPerSample;
        scheduleLoop(events, from, to, samplesPerBeat, numSamples);
        const double loopPos = std::fmod(std::fmod(from, L) + L, L);
        position.store(loopPos);
        int current = 0;
        for (int i = 0; i < p.chordCount; ++i) if (p.chords[(size_t) i].start <= loopPos + 1.0e-9) current = i;
        active.store(current);
        // reference beat, following the loop
        std::array<int64_t, ccp::maxChords> bassStarts {};
        std::array<int, ccp::maxChords> bassNotes {};
        for (int i = 0; i < p.chordCount; ++i) {
            const auto& chord = p.chords[(size_t) i];
            bassStarts[(size_t) i] = (int64_t) std::llround(chord.start * samplesPerBeat);
            bassNotes[(size_t) i] = ((chord.notes[0] % 12) + 12) % 12;
        }
        drums.setBassNotes(bassStarts.data(), bassNotes.data(), p.chordCount);
        const auto loopSamples = (int64_t) std::llround(L * samplesPerBeat);
        const auto at = (int64_t) std::llround(loopPos * samplesPerBeat);
        const int first = (int) juce::jlimit<int64_t>(0, numSamples, loopSamples - at);
        if (first > 0) beatSegments[(size_t) beatSegmentCount++] = { 0, first, at };
        if (first < numSamples) beatSegments[(size_t) beatSegmentCount++] = { first, numSamples - first, 0 };
        if (!hostRunning) internalBeat = to;
        lastHostBeat = hostRunning ? to : -1.0e9;
    } else {
        position.store(-1.0);
        if (auditioning) {
            const double from = auditionBeat, to = from + numSamples * beatsPerSample;
            auto offsetOf = [&](double beat) { return juce::jlimit(0, juce::jmax(0, numSamples - 1), (int) std::floor((beat - from) * samplesPerBeat)); };
            for (const auto& n : auditionNotes) {
                const int note = juce::jlimit(0, 127, n.note);
                if (n.start >= from && n.start < to) events.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) juce::jlimit(1, 127, n.velocity)), offsetOf(n.start));
                const double off = n.start + n.length;
                if (off >= from && off < to) events.addEvent(juce::MidiMessage::noteOff(1, note), offsetOf(off));
            }
            auditionBeat = to;
            double end = 0.0;
            for (const auto& n : auditionNotes) end = juce::jmax(end, n.start + n.length);
            if (to > end) { auditioning = false; releaseSamples = (int64_t) (sr * 0.72); }
        } else {
            // the chord stays lit while it rings out
            releaseSamples -= numSamples;
            if (releaseSamples <= 0) { releaseSamples = 0; active.store(-1); }
        }
    }

    trackNotes(events);
    // MIDI OUT: the loop (and the keyboard) go to the DAW; what came in was used above.
    midi.clear();
    if (*apvts.getRawParameterValue("midiOut") > 0.5f)
        midi.addEvents(events, 0, numSamples, 0);

    if (*apvts.getRawParameterValue("previewOn") > 0.5f) {
        synth.setTempo(bpm);
        synth.render(b, events);
    } else {
        juce::MidiBuffer offs;
        for (const auto m : events) if (m.getMessage().isNoteOff()) offs.addEvent(m.getMessage(), m.samplePosition);
        synth.render(b, offs);
        b.clear();
    }
    // the level is set by MASTER; VOLUME (velocity) only sets the MIDI velocity now
    const float targetGain = *apvts.getRawParameterValue("previewGain");
    b.applyGainRamp(0, numSamples, outputGain, targetGain);
    outputGain = targetGain;
    fx.process(b, 0, numSamples, fxSettings(), bpm);
    const float beatGain = *apvts.getRawParameterValue("previewGain") * 0.4f;
    if (beatSegmentCount == 0)
        drums.render(b, 0, numSamples, 0, bpm, false, beatGain);
    for (int i = 0; i < beatSegmentCount; ++i)
        drums.render(b, beatSegments[(size_t) i].offset, beatSegments[(size_t) i].count, beatSegments[(size_t) i].position,
                     bpm, true, beatGain);
    if (hardStop) {
        // a 3 ms fade so it does not click, then silence and no tail
        const int fade = juce::jmin(numSamples, juce::jmax(1, (int) (sr * 0.003)));
        b.applyGainRamp(0, fade, 1.0f, 0.0f);
        if (numSamples > fade) b.clear(fade, numSamples - fade);
        synth.panic();
        drums.stop();
        fx.reset();
    }
    const float master = juce::Decibels::decibelsToGain((float) *apvts.getRawParameterValue("master"), -60.0f);
    b.applyGainRamp(0, numSamples, masterGain, master);
    masterGain = master;
    for (int c = 0; c < juce::jmin(2, b.getNumChannels()); ++c) {
        const float peak = b.getMagnitude(c, 0, numSamples);
        meter[c].store(juce::jmax(peak, meter[c].load() * 0.82f));
    }
}

bool ChordCodeProProcessor::renderWav(juce::MemoryBlock& destination) {
    const auto p = getProgression();
    if (p.chordCount <= 0) return false;
    const auto options = midiOptions();
    constexpr double rate = 44100.0;
    constexpr int blockSize = 512;
    const double samplesPerBeat = rate * 60.0 / options.bpm;
    const double L = ccp::loopBeats(p);
    const auto loop = (int64_t) std::llround(L * samplesPerBeat);
    const auto notes = ccp::arrangeLoop(p, options);

    PreviewSynth offline;
    offline.prepare(rate, blockSize);
    offline.setTimbre((ccp::Timbre) (int) *apvts.getRawParameterValue("timbre"));
    offline.setTempo(options.bpm);
    FxChain offlineFx;
    offlineFx.prepare(rate, blockSize);
    const auto fxNow = fxSettings();
    juce::AudioBuffer<float> result(2, (int) loop), chunk(2, blockSize);
    result.clear();
    for (int64_t at = 0; at < loop * 2; at += blockSize) {
        const int count = (int) juce::jmin<int64_t>(blockSize, loop * 2 - at);
        juce::MidiBuffer events;
        for (int pass = 0; pass < 2; ++pass)
            for (const auto& n : notes) {
                const auto on = (int64_t) std::llround((pass * L + n.start) * samplesPerBeat);
                const auto off = (int64_t) std::llround((pass * L + n.start + n.length) * samplesPerBeat);
                if (on >= at && on < at + count) events.addEvent(juce::MidiMessage::noteOn(1, juce::jlimit(0, 127, n.note), (juce::uint8) juce::jlimit(1, 127, n.velocity)), (int) (on - at));
                if (off >= at && off < at + count) events.addEvent(juce::MidiMessage::noteOff(1, juce::jlimit(0, 127, n.note)), (int) (off - at));
            }
        chunk.setSize(2, count, false, false, true);
        chunk.clear();
        offline.render(chunk, events);
        chunk.applyGain(*apvts.getRawParameterValue("previewGain"));
        offlineFx.process(chunk, 0, count, fxNow, options.bpm);
        const int64_t from = juce::jmax(at, loop);
        if (at + count > loop)
            for (int c = 0; c < 2; ++c)
                result.copyFrom(c, (int) (from - loop), chunk, c, (int) (from - at), (int) (at + count - from));
    }
    const float peak = result.getMagnitude(0, result.getNumSamples());
    if (!std::isfinite(peak) || peak < 1.0e-5f) return false;
    result.applyGain(0.891f / peak);

    destination.reset();
    auto stream = std::make_unique<juce::MemoryOutputStream>(destination, false);
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), rate, 2, 24, {}, 0));
    if (writer == nullptr) return false;
    stream.release();
    const bool written = writer->writeFromAudioSampleBuffer(result, 0, result.getNumSamples());
    writer.reset();
    return written && destination.getSize() > 44;
}

void ChordCodeProProcessor::playSequence() {
    const double L = ccp::loopBeats(getProgression());
    if (cueBeat.load() >= L) cueBeat.store(0.0);
    command.store(1);
}
// STOP of the space bar / play button: back to where this play started (the cue stays).
void ChordCodeProProcessor::stopPreview() { sequenceRunning = false; command.store(-1); }
void ChordCodeProProcessor::stopButton() {
    if (sequenceRunning.load()) stopPreview();   // back to where it started
    else { cueBeat.store(0.0); command.store(-1); }   // already stopped: back to the start
}
void ChordCodeProProcessor::cueTo(double beat) {
    cueBeat.store(juce::jmax(0.0, beat));
    if (sequenceRunning.load()) { jumpBeat.store(cueBeat.load()); command.store(4); }
}
void ChordCodeProProcessor::audition(int i) { auditionIndex.store(juce::jlimit(0, ccp::maxChords - 1, i)); command.store(2); }

// ---- sessions -------------------------------------------------------------------------------
// v5: "5|bars,count,key,scale,style,mood,complexity,tension,voicing,movement,richness,identity|chord;chord;..."
// chord: degree,root,kind,noteCount,velocity,name,n.n.n,quality,start,length,transition,form,inversion,octave,edited

void ChordCodeProProcessor::persistProgression() {
    const auto p = getProgression();
    juce::String s;
    s << "5|" << p.bars << "," << p.chordCount << "," << p.settings.key << "," << (int) p.settings.scale << "," << (int) p.settings.style
      << "," << (int) p.settings.mood << "," << (int) p.settings.complexity << "," << (int) p.settings.tension
      << "," << (int) p.settings.voicing << "," << p.settings.movement << "," << p.settings.richness << "," << (juce::int64) p.identity << "|";
    for (int i = 0; i < p.chordCount; ++i) {
        const auto& c = p.chords[(size_t) i];
        s << c.degree << "," << c.root << "," << (int) c.kind << "," << c.noteCount << "," << c.velocity << ","
          << juce::String(c.name) << ",";
        for (int n = 0; n < c.noteCount; ++n)
            s << c.notes[(size_t) n] << (n + 1 < c.noteCount ? "." : "");
        s << "," << c.quality << "," << juce::String(c.start, 4) << "," << juce::String(c.length, 4) << "," << (c.transition ? 1 : 0)
          << "," << c.form << "," << c.inversion << "," << c.octave << "," << (c.edited ? 1 : 0) << ";";
    }
    apvts.state.setProperty("progressionV5", s, nullptr);
    juce::String lockText;
    for (int i = 0; i < ccp::maxChords; ++i) lockText << (isLocked(i) ? "1" : "0");
    apvts.state.setProperty("locksV2", lockText, nullptr);
}

namespace {
bool readChord(const juce::StringArray& fields, ccp::Chord& c) {
    if (fields.size() < 7) return false;
    c.degree = juce::jlimit(0, 6, fields[0].getIntValue());
    c.root = ((fields[1].getIntValue() % 12) + 12) % 12;
    c.kind = (ccp::ChordKind) juce::jlimit(0, (int) ccp::ChordKind::count - 1, fields[2].getIntValue());
    c.noteCount = juce::jlimit(1, ccp::maxNotes, fields[3].getIntValue());
    c.velocity = juce::jlimit(1, 127, fields[4].getIntValue());
    c.name = fields[5].toStdString();
    const auto notes = juce::StringArray::fromTokens(fields[6], ".", "");
    if (notes.size() != c.noteCount) return false;
    for (int n = 0; n < c.noteCount; ++n) c.notes[(size_t) n] = notes[n].getIntValue();
    c.quality = fields.size() >= 8 ? juce::jlimit(-1, ccp::chromaticQualityCount - 1, fields[7].getIntValue()) : -1;
    return true;
}
}

// 1.x sessions have no timing: the chords get the 1.4 timing (DURAÇÃO and ALTERNÂNCIA), stretched to the nearest 2, 4 or 8 bars.
bool ChordCodeProProcessor::restoreProgression(double legacyBeatsPerChord, int legacyGroove) {
    ccp::Progression p;
    const auto v5 = apvts.state.getProperty("progressionV5").toString();
    if (v5.isNotEmpty()) {
        const auto sections = juce::StringArray::fromTokens(v5, "|", "");
        if (sections.size() != 3 || sections[0] != "5") return false;
        const auto meta = juce::StringArray::fromTokens(sections[1], ",", "");
        if (meta.size() < 12) return false;
        p.bars = meta[0].getIntValue();
        p.chordCount = juce::jlimit(1, ccp::maxChords, meta[1].getIntValue());
        p.settings.key = meta[2].getIntValue();
        p.settings.scale = (ccp::ScaleType) juce::jlimit(0, (int) ccp::ScaleType::count - 1, meta[3].getIntValue());
        p.settings.style = (ccp::Style) juce::jlimit(0, (int) ccp::Style::count - 1, meta[4].getIntValue());
        p.settings.mood = (ccp::Mood) juce::jlimit(0, (int) ccp::Mood::count - 1, meta[5].getIntValue());
        p.settings.complexity = (ccp::Complexity) juce::jlimit(0, (int) ccp::Complexity::count - 1, meta[6].getIntValue());
        p.settings.tension = (ccp::Tension) juce::jlimit(0, (int) ccp::Tension::count - 1, meta[7].getIntValue());
        p.settings.voicing = (ccp::Voicing) juce::jlimit(0, (int) ccp::Voicing::count - 1, meta[8].getIntValue());
        p.settings.movement = juce::jlimit(0, 4, meta[9].getIntValue());
        p.settings.richness = juce::jlimit(0, 3, meta[10].getIntValue());
        p.identity = (uint64_t) meta[11].getLargeIntValue();
        const auto chordTokens = juce::StringArray::fromTokens(sections[2], ";", "");
        if (chordTokens.size() != p.chordCount) return false;
        for (int i = 0; i < p.chordCount; ++i) {
            const auto fields = juce::StringArray::fromTokens(chordTokens[i], ",", "");
            auto& c = p.chords[(size_t) i];
            if (fields.size() < 15 || !readChord(fields, c)) return false;
            c.start = fields[8].getDoubleValue();
            c.length = fields[9].getDoubleValue();
            c.transition = fields[10].getIntValue() != 0;
            c.form = juce::jlimit(-1, (int) ccp::Voicing::count - 1, fields[11].getIntValue());
            c.inversion = juce::jlimit(0, 2, fields[12].getIntValue());
            c.octave = juce::jlimit(-1, 1, fields[13].getIntValue());
            c.edited = fields[14].getIntValue() != 0;
            c.function = ccp::HarmonyEngine::functionOf(p.settings, c);
        }
    } else {
        // 1.1 - 1.4 ("progressionV2", formats 2 to 4)
        const auto text = apvts.state.getProperty("progressionV2").toString();
        const auto sections = juce::StringArray::fromTokens(text, "|", "");
        if (sections.size() != 3 || (sections[0] != "2" && sections[0] != "3" && sections[0] != "4")) return false;
        const auto meta = juce::StringArray::fromTokens(sections[1], ",", "");
        if (meta.size() < 9) return false;
        p.chordCount = juce::jlimit(2, 8, meta[0].getIntValue());
        p.settings.key = meta[1].getIntValue();
        p.settings.scale = (ccp::ScaleType) meta[2].getIntValue();
        if (sections[0] == "2") {
            const int oldStyle = meta[3].getIntValue(), oldMood = meta[4].getIntValue();
            p.settings.style = (ccp::Style) (oldStyle == 13 ? 0 : oldStyle + 1);
            p.settings.mood = (ccp::Mood) (oldMood == 12 ? 0 : oldMood + 1);
        } else {
            p.settings.style = (ccp::Style) meta[3].getIntValue();
            p.settings.mood = (ccp::Mood) meta[4].getIntValue();
        }
        p.settings.complexity = (ccp::Complexity) meta[5].getIntValue();
        if (sections[0] != "4" && p.settings.complexity == ccp::Complexity::full) p.settings.complexity = ccp::Complexity::automatic;
        p.settings.tension = (ccp::Tension) meta[6].getIntValue();
        p.settings.voicing = (ccp::Voicing) meta[7].getIntValue();
        p.identity = (uint64_t) meta[8].getLargeIntValue();
        const auto chordTokens = juce::StringArray::fromTokens(sections[2], ";", "");
        if (chordTokens.size() != p.chordCount) return false;
        ccp::MidiOptions legacy;
        legacy.beatsPerChord = legacyBeatsPerChord;
        legacy.groove = (ccp::Groove) juce::jlimit(0, (int) ccp::Groove::count - 1, legacyGroove);
        const double total = ccp::legacyChordStartBeats(legacy, p.chordCount);
        p.bars = total <= 8.0 ? 2 : (total <= 16.0 ? 4 : 8);
        const double stretch = p.bars * 4.0 / juce::jmax(0.5, total);
        for (int i = 0; i < p.chordCount; ++i) {
            auto& c = p.chords[(size_t) i];
            if (!readChord(juce::StringArray::fromTokens(chordTokens[i], ",", ""), c)) return false;
            c.start = ccp::legacyChordStartBeats(legacy, i) * stretch;
            c.length = ccp::legacyChordLengthBeats(legacy, i) * stretch;
            c.function = ccp::HarmonyEngine::functionOf(p.settings, c);
        }
        p.chords[(size_t) (p.chordCount - 1)].length = p.bars * 4.0 - p.chords[(size_t) (p.chordCount - 1)].start;
    }
    if (!ccp::HarmonyEngine::valid(p)) return false;
    setProgressionNow(p);
    setChoice("style", (int) p.settings.style);
    setChoice("mood", (int) p.settings.mood);
    resolvedKey.store(p.settings.key);
    resolvedScale.store((int) p.settings.scale);
    const auto optionText = apvts.state.getProperty("optionLocks").toString();
    for (int i = 0; i < optionCount; ++i) optionLocks[(size_t) i].store(i < optionText.length() && optionText[i] == '1');
    const auto lockText = apvts.state.getProperty("locksV2").toString();
    for (int i = 0; i < ccp::maxChords; ++i)
        locks[(size_t) i].store(i < lockText.length() && lockText[i] == '1');
    persistProgression();
    return true;
}

void ChordCodeProProcessor::getStateInformation(juce::MemoryBlock& d) {
    persistProgression();
    if (auto xml = apvts.copyState().createXml()) {
        xml->setAttribute("timbreOrder", 3);
        xml->setAttribute("complexityOrder", 2);
        xml->setAttribute("rhythmOrder", 2);
        copyXmlToBinary(*xml, d);
    }
}

void ChordCodeProProcessor::setStateInformation(const void* d, int n) {
    if (auto xml = getXmlFromBinary(d, n))
        if (xml->hasTagName(apvts.state.getType())) {
            const int timbreOrder = xml->getIntAttribute("timbreOrder", 1);
            const int complexityOrder = xml->getIntAttribute("complexityOrder", 1);
            const int rhythmOrder = xml->getIntAttribute("rhythmOrder", 1);
            double legacyBeats = 2.0;
            int legacyGroove = 0;
            for (auto* param : xml->getChildWithTagNameIterator("PARAM")) {
                const auto id = param->getStringAttribute("id");
                if (id == "timbre" && timbreOrder < 3) {
                    int old = param->getIntAttribute("value");
                    if (timbreOrder < 2) old = (old + 1) % 7;
                    using T = ccp::Timbre;
                    static constexpr T map[] { T::piano, T::rhodes, T::supersaw, T::houseOrgan, T::darkPad, T::strings, T::piano };
                    param->setAttribute("value", (int) map[juce::jlimit(0, 6, old)]);
                }
                if (id == "complexity" && complexityOrder < 2 && param->getIntAttribute("value") == 3)
                    param->setAttribute("value", (int) ccp::Complexity::automatic);
                if (id == "length") { static constexpr double beats[] { 1.0, 2.0, 4.0 }; legacyBeats = beats[juce::jlimit(0, 2, param->getIntAttribute("value"))]; }
                if (id == "groove") legacyGroove = param->getIntAttribute("value");
                // 1.4 had 17 grooves and no AUTOMÁTICO; its value stays what it was (the three new grooves come after).
                (void) rhythmOrder;
            }
            xml->removeAttribute("timbreOrder");
            xml->removeAttribute("complexityOrder");
            xml->removeAttribute("rhythmOrder");
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            if (!restoreProgression(legacyBeats, legacyGroove)) {
                setProgressionNow(generator.generate(settingsFromParams()));
            }
        }
}

juce::AudioProcessorEditor* ChordCodeProProcessor::createEditor() { return new ChordCodeProEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChordCodeProProcessor; }
// ---- MIDI keyboard -------------------------------------------------------------------------

namespace {
int wrap12(int n) { n %= 12; return n < 0 ? n + 12 : n; }
ccp::ChordKind keyboardKind(const ccp::GenerationSettings& s) {
    switch (s.complexity) {
        case ccp::Complexity::simple: return ccp::ChordKind::triad;
        case ccp::Complexity::colorful: return ccp::ChordKind::add9;
        case ccp::Complexity::rich: return ccp::ChordKind::seventh;
        default: break;
    }
    const bool rich = s.style == ccp::Style::rnb || s.style == ccp::Style::loFi || s.style == ccp::Style::jazz
                   || s.mood == ccp::Mood::romantic || s.mood == ccp::Mood::mysterious;
    return rich ? ccp::ChordKind::seventh : ccp::ChordKind::triad;
}
}

void ChordCodeProProcessor::refreshKeyboardChords() {
    const auto s = settingsFromParams();
    const uint64_t hash = (uint64_t) s.key | ((uint64_t) s.scale << 4) | ((uint64_t) s.complexity << 8)
                        | ((uint64_t) s.voicing << 12) | ((uint64_t) s.style << 16) | ((uint64_t) s.mood << 24) | ((uint64_t) s.richness << 32);
    if (hash == keyboardSettingsHash) return;
    keyboardSettingsHash = hash;
    const auto kind = keyboardKind(s);
    for (int d = 0; d < 7; ++d) {
        const auto chord = ccp::HarmonyEngine::buildChord(s, d, kind);
        keyboardChordSizes[(size_t) d] = chord.noteCount;
        keyboardChords[(size_t) d] = chord.notes;
    }
}

void ChordCodeProProcessor::handleKeyboard(const juce::MidiBuffer& incoming, juce::MidiBuffer& out, int numSamples) {
    const int mode = juce::jlimit(0, (int) KeyMode::count - 1, (int) *apvts.getRawParameterValue("keyMode"));
    if (mode != lastKeyMode) {
        // Release everything the previous mode was holding.
        for (int n = 0; n < 128; ++n)
            if (keySounding[(size_t) n] > 0 || heldChordSize[(size_t) n] > 0) out.addEvent(juce::MidiMessage::noteOff(1, n), 0);
        heldChordSize.fill(0);
        keySounding.fill(0);
        lastKeyMode = mode;
    }
    const bool chordMode = mode != (int) KeyMode::notes;
    if (chordMode) refreshKeyboardChords();
    const auto resolved = settingsFromParams();
    const auto scale = ccp::HarmonyEngine::scaleNotes(resolved.key, resolved.scale);
    const bool capturing = captureSlot.load(std::memory_order_relaxed) >= 0;

    for (const auto metadata : incoming) {
        const auto message = metadata.getMessage();
        const int at = juce::jlimit(0, juce::jmax(0, numSamples - 1), metadata.samplePosition);
        if (!message.isNoteOnOrOff()) { out.addEvent(message, at); continue; }
        const int key = message.getNoteNumber();

        if (capturing) {
            const juce::SpinLock::ScopedTryLockType lock(captureLock);
            if (lock.isLocked() && !captureReady) {
                if (message.isNoteOn()) {
                    ++captureHeld;
                    if (chordMode) {
                        int degree = 0;
                        if (mode == (int) KeyMode::whiteKeys) {
                            static constexpr int white[] { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
                            degree = white[wrap12(key)];
                        } else {
                            for (int d = 1; d < 7; ++d)
                                if (wrap12(key - scale[(size_t) d]) < wrap12(key - scale[(size_t) degree])) degree = d;
                        }
                        // Record the notes exactly as they sound, in the octave that was played.
                        const int lowest = keyboardChords[(size_t) degree][0];
                        const int shift = 12 * (int) std::lround((double) (key - lowest) / 12.0);
                        captureCount = 0;
                        for (int i = 0; i < keyboardChordSizes[(size_t) degree] && i < (int) captureNotes.size(); ++i)
                            captureNotes[(size_t) captureCount++] = juce::jlimit(0, 127, keyboardChords[(size_t) degree][(size_t) i] + shift);
                        captureDegree = degree;
                        captureReady = true;
                    } else if (captureCount < (int) captureNotes.size()) {
                        bool known = false;
                        for (int i = 0; i < captureCount; ++i) known |= captureNotes[(size_t) i] == key;
                        if (!known) captureNotes[(size_t) captureCount++] = key;
                    }
                } else {
                    captureHeld = juce::jmax(0, captureHeld - 1);
                    // The chord is complete when every key has been let go.
                    if (!chordMode && captureHeld == 0 && captureCount > 0) captureReady = true;
                }
            }
        }

        if (!chordMode) { out.addEvent(message, at); continue; }

        auto& held = heldChord[(size_t) key];
        auto& heldSize = heldChordSize[(size_t) key];
        if (message.isNoteOn()) {
            for (int i = 0; i < heldSize; ++i) {   // retrigger of the same key
                const int n = held[(size_t) i];
                if (--keySounding[(size_t) n] <= 0) { keySounding[(size_t) n] = 0; out.addEvent(juce::MidiMessage::noteOff(1, n), at); }
            }
            int degree = 0;
            if (mode == (int) KeyMode::whiteKeys) {
                static constexpr int white[] { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 };
                degree = white[wrap12(key)];
            } else {
                for (int d = 1; d < 7; ++d)
                    if (wrap12(key - scale[(size_t) d]) < wrap12(key - scale[(size_t) degree])) degree = d;
            }
            // The chord follows the octave you play in: its lowest note lands near the key pressed.
            const int lowest = keyboardChords[(size_t) degree][0];
            const int shift = 12 * (int) std::lround((double) (key - lowest) / 12.0);
            heldSize = 0;
            for (int i = 0; i < keyboardChordSizes[(size_t) degree]; ++i) {
                const int n = juce::jlimit(0, 127, keyboardChords[(size_t) degree][(size_t) i] + shift);
                held[(size_t) heldSize++] = n;
                if (keySounding[(size_t) n]++ > 0) out.addEvent(juce::MidiMessage::noteOff(1, n), at);
                out.addEvent(juce::MidiMessage::noteOn(1, n, message.getVelocity()), at);
            }
        } else {
            for (int i = 0; i < heldSize; ++i) {
                const int n = held[(size_t) i];
                if (--keySounding[(size_t) n] <= 0) { keySounding[(size_t) n] = 0; out.addEvent(juce::MidiMessage::noteOff(1, n), at); }
            }
            heldSize = 0;
        }
    }
}

void ChordCodeProProcessor::armCapture(int slot) {
    const juce::SpinLock::ScopedLockType lock(captureLock);
    captureCount = 0; captureHeld = 0; captureDegree = -1; captureReady = false;
    captureSlot.store(slot >= 0 && slot < getProgression().chordCount && captureSlot.load() != slot ? slot : -1);
}

ccp::Chord ChordCodeProProcessor::chordFromNotes(const ccp::GenerationSettings& settings, std::vector<int> notes) {
    std::sort(notes.begin(), notes.end());
    notes.erase(std::unique(notes.begin(), notes.end()), notes.end());
    if (notes.empty()) return {};
    static constexpr const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const auto scale = ccp::HarmonyEngine::scaleNotes(settings.key, settings.scale);
    const int bass = wrap12(notes.front());

    std::set<int> classes;
    for (int n : notes) classes.insert(wrap12(n));
    if (classes.size() < 3) {
        // One note or two: the scale's chord on the lowest note (major if it is outside the scale).
        int degree = -1;
        for (int d = 0; d < 7; ++d) if (scale[(size_t) d] == bass) degree = d;
        auto chord = degree >= 0 ? ccp::HarmonyEngine::buildChord(settings, degree, ccp::ChordKind::triad)
                                 : ccp::HarmonyEngine::buildChromaticChord(settings, bass, 0);
        const int shift = 12 * ((notes.front() - chord.notes[0]) / 12);
        for (int i = 0; i < chord.noteCount; ++i) chord.notes[(size_t) i] = juce::jlimit(0, 127, chord.notes[(size_t) i] + shift);
        return chord;
    }

    // Best root and quality: every played pitch class explained, few missing, bass as root preferred.
    struct Quality { const char* suffix; std::vector<int> intervals; };
    static const std::vector<Quality> qualities { { "", { 0, 4, 7 } }, { "m", { 0, 3, 7 } }, { "7", { 0, 4, 7, 10 } },
        { "maj7", { 0, 4, 7, 11 } }, { "m7", { 0, 3, 7, 10 } }, { "dim", { 0, 3, 6 } }, { "m7b5", { 0, 3, 6, 10 } },
        { "dim7", { 0, 3, 6, 9 } }, { "aug", { 0, 4, 8 } }, { "sus2", { 0, 2, 7 } }, { "sus4", { 0, 5, 7 } },
        { "add9", { 0, 2, 4, 7 } }, { "9", { 0, 2, 4, 7, 10 } }, { "maj9", { 0, 2, 4, 7, 11 } }, { "m9", { 0, 2, 3, 7, 10 } } };
    int bestRoot = bass, bestQuality = 0, bestScore = -1000;
    for (int root : classes) {
        for (int q = 0; q < (int) qualities.size(); ++q) {
            std::set<int> wanted;
            for (int i : qualities[(size_t) q].intervals) wanted.insert(wrap12(root + i));
            int score = 0;
            for (int c : classes) score += wanted.count(c) ? 4 : -6;
            for (int w : wanted) if (!classes.count(w)) score -= w == wrap12(root + 7) ? 1 : 5;   // a missing fifth is fine
            if (root == bass) score += 2;
            score -= (int) qualities[(size_t) q].intervals.size() / 4;   // prefer the simpler name on ties
            if (score > bestScore) { bestScore = score; bestRoot = root; bestQuality = q; }
        }
    }
    ccp::Chord chord;
    chord.root = bestRoot;
    chord.quality = bestQuality;
    chord.kind = ccp::ChordKind::triad;
    int degree = 0;
    for (int d = 1; d < 7; ++d) if (wrap12(bestRoot - scale[(size_t) d]) < wrap12(bestRoot - scale[(size_t) degree])) degree = d;
    chord.degree = degree;
    chord.name = std::string(names[bestRoot]) + qualities[(size_t) bestQuality].suffix;
    if (bass != bestRoot) chord.name += std::string("/") + names[bass];
    // Keep the exact voicing (up to five notes, dropping doubled pitch classes first from the top).
    std::vector<int> kept;
    std::set<int> seen;
    for (int n : notes) if (seen.insert(wrap12(n)).second) kept.push_back(n);
    for (int n : notes) if ((int) kept.size() < 3 && std::find(kept.begin(), kept.end(), n) == kept.end()) kept.push_back(n);
    std::sort(kept.begin(), kept.end());
    if ((int) kept.size() > ccp::maxNotes) kept.resize((size_t) ccp::maxNotes);
    chord.noteCount = (int) kept.size();
    for (int i = 0; i < chord.noteCount; ++i) chord.notes[(size_t) i] = kept[(size_t) i];
    chord.velocity = 88;
    return chord;
}

bool ChordCodeProProcessor::applyPendingCapture() {
    int slot = captureSlot.load();
    if (slot < 0) return false;
    std::vector<int> notes;
    int degree = -1;
    {
        const juce::SpinLock::ScopedLockType lock(captureLock);
        if (!captureReady) return false;
        notes.assign(captureNotes.begin(), captureNotes.begin() + captureCount);
        degree = captureDegree;
        captureReady = false; captureCount = 0; captureHeld = 0; captureDegree = -1;
        captureSlot.store(-1);
    }
    auto p = getProgression();
    if (slot >= p.chordCount) return false;
    const auto original = p.chords[(size_t) slot];
    // Keep the notes exactly as they sounded (same octave and voicing), named by root and quality.
    p.chords[(size_t) slot] = chordFromNotes(p.settings, notes);
    if (degree >= 0 && !notes.empty()) {
        // Chord modes: named after the key pressed (G, not G/B for an inverted voicing).
        const auto settings = settingsFromParams();
        const auto rootPosition = ccp::HarmonyEngine::buildChord(settings, degree, keyboardKind(settings));
        auto named = chordFromNotes(settings, std::vector<int>(rootPosition.notes.begin(), rootPosition.notes.begin() + rootPosition.noteCount));
        if (named.quality >= 0) {
            named.name = named.name.substr(0, named.name.find('/'));
            std::sort(notes.begin(), notes.end());
            named.noteCount = juce::jmin(ccp::maxNotes, (int) notes.size());
            for (int i = 0; i < named.noteCount; ++i) named.notes[(size_t) i] = notes[(size_t) i];
            p.chords[(size_t) slot] = named;
        }
    }
    if (p.chords[(size_t) slot].noteCount < 3) return false;
    {
        auto& c = p.chords[(size_t) slot];
        c.start = original.start; c.length = original.length; c.transition = false;
        c.edited = true; c.function = ccp::HarmonyEngine::functionOf(p.settings, c);
    }
    ++p.identity;
    publish(p);
    locks[(size_t) slot].store(true);
    persistProgression();
    return true;
}

// ---- LINK --------------------------------------------------------------------------------------
namespace {
juce::String linkDegree(const ccp::Chord& chord, int key) {
    static const char* numerals[] { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* chromatic[] { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
    auto numeral = chord.quality >= 0 ? juce::String(chromatic[(size_t) (((chord.root - key) % 12 + 12) % 12)])
                                      : juce::String(numerals[(size_t) juce::jlimit(0, 6, chord.degree)]);
    auto suffix = juce::String::fromUTF8(chord.name.c_str()).substring(1);
    if (suffix.startsWithChar('#') || suffix.startsWithChar('b')) suffix = suffix.substring(1);
    if (suffix.startsWith("dim") || suffix.startsWith("m7b5")) return numeral.toLowerCase() + juce::String::fromUTF8("°");
    if (suffix.startsWithChar('m') && ! suffix.startsWith("maj")) return numeral.toLowerCase();
    return numeral;
}
}

AudioMakersLink::LinkState ChordCodeProProcessor::linkState() const {
    static const char* pitch[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* scaleIds[] { "major", "naturalMinor", "harmonicMinor", "melodicMinor", "dorian", "phrygian", "lydian", "mixolydian", "phrygianDominant" };
    static_assert(std::size(scaleIds) == (size_t) ccp::ScaleType::count);
    const auto p = getProgression();
    AudioMakersLink::LinkState s;
    s.source = "Chord Code";
    s.sourceVersion = JucePlugin_VersionString;
    s.instance = linkInstance;
    s.updated = juce::Time::currentTimeMillis();
    {
        const juce::SpinLock::ScopedLockType l(progressionLock);
        s.serial = (juce::int64) progressionSerial;
    }
    s.key = ((p.settings.key % 12) + 12) % 12;
    s.keyName = pitch[s.key];
    s.scale = scaleIds[(size_t) p.settings.scale];
    s.scaleName = juce::String::fromUTF8(ccp::scaleName(p.settings.scale));
    for (int n : ccp::HarmonyEngine::scaleNotes(s.key, p.settings.scale)) s.scaleNotes.push_back(((n % 12) + 12) % 12);
    s.bpm = hostBpm();
    s.bars = p.bars;
    s.beatsPerBar = 4;
    s.loopBeats = ccp::loopBeats(p);
    s.style = juce::String::fromUTF8(ccp::styleName(p.settings.style));
    s.mood = juce::String::fromUTF8(ccp::moodName(p.settings.mood));
    for (int i = 0; i < p.chordCount; ++i) {
        const auto& c = p.chords[(size_t) i];
        AudioMakersLink::LinkChord lc;
        lc.start = c.start; lc.length = c.length;
        lc.name = juce::String::fromUTF8(c.name.c_str());
        lc.root = ((c.root % 12) + 12) % 12;
        for (int n = 0; n < c.noteCount; ++n) lc.notes.push_back(c.notes[(size_t) n]);
        std::sort(lc.notes.begin(), lc.notes.end());
        lc.bass = lc.notes.empty() ? 0 : lc.notes.front();
        lc.degree = linkDegree(c, s.key);
        lc.function = c.function == ccp::Function::tonic ? "tonic" : c.function == ccp::Function::subdominant ? "subdominant" : "dominant";
        s.chords.push_back(std::move(lc));
    }
    auto options = midiOptions();
    options.layer = ccp::Layer::bass;
    for (const auto& n : ccp::arrangeLoop(p, options))
        s.bassLine.push_back({ n.start, n.length, n.note, n.velocity });
    std::sort(s.bassLine.begin(), s.bassLine.end(), [](const auto& a, const auto& b) { return a.start < b.start; });
    return s;
}

void ChordCodeProProcessor::publishLinkNow() {
    const int channel = linkChannel();
    if (channel <= 0) return;
    const auto s = linkState();
    if (AudioMakersLink::write(channel, s)) {
        ++linkWriteCount;
        linkSerial = (uint64_t) s.serial;
        linkLastChannel = channel;
        linkLastBpm = s.bpm;
        linkLastWrite = s.updated;
    }
}

// Message thread, every 400 ms: writes when the loop, the BPM or the channel changed, and every 5 s so a
// listener can tell the sender is still open (the "updated" field).
void ChordCodeProProcessor::timerCallback() {
    const int channel = linkChannel();
    if (channel <= 0) { linkLastChannel = 0; return; }
    uint64_t serial;
    {
        const juce::SpinLock::ScopedLockType l(progressionLock);
        serial = progressionSerial;
    }
    const auto now = juce::Time::currentTimeMillis();
    if (serial != linkSerial || channel != linkLastChannel || std::abs(hostBpm() - linkLastBpm) > 0.01 || now - linkLastWrite > 5000)
        publishLinkNow();
}
