#include "Core/MidiFile.h"
#include "Core/Music.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <iostream>
#include <set>

using namespace ccp;

static uint32_t be32(const std::vector<uint8_t>& b, size_t p) {
    return ((uint32_t) b[p] << 24) | ((uint32_t) b[p + 1] << 16) | ((uint32_t) b[p + 2] << 8) | b[p + 3];
}

static bool same(const Progression& a, const Progression& b) {
    if (a.chordCount != b.chordCount) return false;
    for (int i = 0; i < a.chordCount; ++i) {
        const auto& x = a.chords[(size_t) i];
        const auto& y = b.chords[(size_t) i];
        if (x.degree != y.degree || x.kind != y.kind || x.noteCount != y.noteCount || x.name != y.name) return false;
        for (int n = 0; n < x.noteCount; ++n) if (x.notes[(size_t) n] != y.notes[(size_t) n]) return false;
    }
    return true;
}

static int countStatus(const std::vector<uint8_t>& bytes, uint8_t status) {
    int result = 0;
    for (size_t i = 22; i + 2 < bytes.size(); ++i) if (bytes[i] == status) ++result;
    return result;
}

static std::string baseName(const std::string& name) {
    // root + whether the chord is minor, diminished, sus or dominant: what a knob must never change
    size_t at = name.size() > 1 && (name[1] == '#' || name[1] == 'b') ? 2 : 1;
    const std::string root = name.substr(0, at), rest = name.substr(at, name.find('/') == std::string::npos ? std::string::npos : name.find('/') - at);
    const bool dim = rest.rfind("dim", 0) == 0 || rest.find("b5") != std::string::npos;
    const bool minor = !dim && rest.rfind("m", 0) == 0 && rest.rfind("maj", 0) != 0;
    const bool sus = rest.find("sus") != std::string::npos;
    const bool dominant = !minor && !dim && !sus && (rest.rfind("7", 0) == 0 || rest.rfind("9", 0) == 0 || rest.rfind("13", 0) == 0);
    if (!minor && !dim && !sus && rest.rfind("11", 0) == 0) return root + ":11";   // "11" is named the same with or without b7
    return root + (dim ? ":dim" : minor ? ":m" : sus ? ":sus" : dominant ? ":dom" : ":M");
}
static bool sameBaseName(const std::string& a, const std::string& b) {
    // a major chord may take a seventh (G -> G7, A -> A7 into Dm); minor, diminished and sus never change
    auto family = [](std::string n) { for (const char* t : { ":dom", ":11" }) { const auto at = n.find(t); if (at != std::string::npos) n = n.substr(0, at) + ":M"; } return n; };
    return family(baseName(a)) == family(baseName(b));
}

int main() {
    for (int key = 0; key < 12; ++key) {
        for (int si = 0; si < (int) ScaleType::count; ++si) {
            auto notes = HarmonyEngine::scaleNotes(key, (ScaleType) si);
            assert(std::set<int>(notes.begin(), notes.end()).size() == 7);
            for (int degree = 0; degree < 7; ++degree) {
                for (int kind = 0; kind < (int) ChordKind::count; ++kind) {
                    GenerationSettings settings;
                    settings.key = key;
                    settings.scale = (ScaleType) si;
                    settings.style = Style::jazz;
                    settings.mood = Mood::romantic;
                    settings.complexity = Complexity::rich;
                    settings.voicing = (Voicing) (kind % (int) Voicing::count);
                    auto chord = HarmonyEngine::buildChord(settings, degree, (ChordKind) kind, nullptr, degree);
                    assert(chord.noteCount >= 3 && chord.noteCount <= maxNotes);
                    assert(!chord.name.empty());
                    for (int i = 0; i < chord.noteCount; ++i) {
                        assert(chord.notes[(size_t) i] >= 0 && chord.notes[(size_t) i] <= 127);
                        if (i) assert(chord.notes[(size_t) i] > chord.notes[(size_t) (i - 1)]);
                    }
                }
            }
        }
    }

    GenerationSettings base;
    base.key = 9;
    base.scale = ScaleType::naturalMinor;
    base.style = Style::trap;
    base.mood = Mood::dark;
    base.complexity = Complexity::automatic;

    // Same seed, same loops; every loop fills its bars exactly.
    ProgressionGenerator a(42), b(42);
    for (int i = 0; i < 24; ++i) {
        auto p = a.generate(base), q = b.generate(base);
        assert(same(p, q));
        assert(HarmonyEngine::valid(p));
        assert(p.bars == 4);
    }

    // Every style, loop size and MOVIMENTO gives a valid loop.
    ProgressionGenerator all(3);
    for (int st = 0; st < (int) Style::count; ++st)
        for (int mv = 0; mv <= 4; ++mv)
            for (int bars : { 2, 4, 8 }) {
                GenerationSettings s;
                s.style = (Style) st; s.movement = mv; s.scale = st % 2 ? ScaleType::naturalMinor : ScaleType::major;
                auto p = all.generate(s, nullptr, {}, bars);
                assert(HarmonyEngine::valid(p) && p.bars == bars);
                if (mv == 0) assert(p.chordCount <= bars);                 // PARADO: at most one chord per bar
                for (int i = 0; i < p.chordCount; ++i) assert(p.chords[(size_t) i].length >= 0.5);
            }

    // The genre drives the harmonic rhythm: Jazz moves more than Trap, and plays more dominants.
    {
        ProgressionGenerator g(11);
        GenerationSettings trap, jazz;
        trap.style = Style::trap; jazz.style = Style::jazz;
        double trapChords = 0, jazzChords = 0;
        int jazzDominants = 0, trapDominants = 0, jazzSevenths = 0;
        for (int i = 0; i < 80; ++i) {
            auto x = g.generate(trap), y = g.generate(jazz);
            trapChords += x.chordCount; jazzChords += y.chordCount;
            for (int c = 0; c < x.chordCount; ++c) trapDominants += x.chords[(size_t) c].function == Function::dominant;
            for (int c = 0; c < y.chordCount; ++c) {
                jazzDominants += y.chords[(size_t) c].function == Function::dominant;
                const auto& ch = y.chords[(size_t) c];
                jazzSevenths += ch.quality >= 0 ? chromaticQualityIntervals(ch.quality).size() >= 4 : ch.kind != ChordKind::triad;
            }
        }
        assert(jazzChords > trapChords * 1.25);
        assert(jazzDominants > trapDominants);
        assert(jazzSevenths > (int) (jazzChords * 0.6));
    }

    // No repeats in a row of generations.
    ProgressionGenerator generator(7);
    std::set<std::string> recent;
    for (int i = 0; i < 40; ++i) {
        auto p = generator.generate(base);
        assert(HarmonyEngine::valid(p));
        std::string key;
        for (int c = 0; c < p.chordCount; ++c) key += p.chords[(size_t) c].name + "@" + std::to_string(p.chords[(size_t) c].start) + " ";
        assert(recent.insert(key).second);
    }

    auto p = generator.generate(base);
    std::array<bool, maxChords> locked {};
    locked[0] = true;
    auto lockedVariation = generator.variation(p, locked);
    assert(HarmonyEngine::valid(lockedVariation));
    assert(lockedVariation.chords[0].notes == p.chords[0].notes);
    assert(lockedVariation.chordCount == p.chordCount);
    for (int i = 0; i < p.chordCount; ++i) assert(lockedVariation.chords[(size_t) i].start == p.chords[(size_t) i].start);
    assert(!same(lockedVariation, p));

    // GERAR with a lock keeps the locked chord and the loop's rhythm.
    auto relocked = generator.generate(base, &p, locked, 4);
    assert(HarmonyEngine::valid(relocked) && relocked.chords[0].name == p.chords[0].name && relocked.chordCount == p.chordCount);

    // 4 -> 8 bars keeps the first four bars; 8 -> 2 keeps the start.
    auto extended = generator.resize(p, 8);
    assert(extended.bars == 8 && HarmonyEngine::valid(extended));
    for (int i = 0; i < p.chordCount; ++i) assert(extended.chords[(size_t) i].name == p.chords[(size_t) i].name);
    auto shorter = generator.resize(extended, 2);
    assert(shorter.bars == 2 && HarmonyEngine::valid(shorter));

    auto alternatives = generator.alternatives(p, 1);
    assert(alternatives.size() >= 3);
    for (const auto& alt : alternatives) assert(alt.chord.name != p.chords[1].name && !alt.reason.empty());

    std::set<std::string> chordVariations;
    auto cursor = p;
    for (int i = 0; i < 10; ++i) {
        auto next = generator.regenerateChord(cursor, 1);
        assert(HarmonyEngine::valid(next));
        assert(next.chords[1].start == p.chords[1].start);
        chordVariations.insert(next.chords[1].name);
        cursor = next;
    }
    assert(chordVariations.size() >= 6);

    // Knobs and options never rewrite the harmony: same roots and bases, same rhythm; only the colour changes.
    {
        int coloured = 0, checked = 0;
        for (int st = 0; st < (int) Style::count; ++st)
            for (int round = 0; round < 6; ++round) {
                GenerationSettings g; g.key = (st * 5 + round) % 12; g.scale = round % 2 ? ScaleType::major : ScaleType::naturalMinor;
                g.style = (Style) st; g.complexity = (Complexity) (round % 4);
                ProgressionGenerator gen((uint32_t) (st * 31 + round));
                const auto original = gen.generate(g, nullptr, {}, round % 3 == 0 ? 8 : 4);
                for (int cx = 0; cx < (int) Complexity::count; ++cx) {
                    auto next = g; next.complexity = (Complexity) cx; next.mood = (Mood) ((cx + round) % (int) Mood::count);
                    next.style = (Style) ((st + cx) % (int) Style::count); next.scale = ScaleType::dorian; next.movement = cx % 5;
                    const auto r = gen.recolor(original, next);
                    assert(HarmonyEngine::valid(r));
                    assert(r.chordCount == original.chordCount && r.bars == original.bars);
                    assert(r.settings.key == original.settings.key && r.settings.scale == original.settings.scale);
                    for (int i = 0; i < r.chordCount; ++i) {
                        const auto& a = original.chords[(size_t) i]; const auto& b = r.chords[(size_t) i];
                        assert(a.start == b.start && a.length == b.length && a.root == b.root);
                        if (!sameBaseName(a.name, b.name)) { std::cerr << a.name << " -> " << b.name << "\n"; assert(false); }
                        ++checked; if (a.name != b.name) ++coloured;
                    }
                }
            }
        assert(checked > 1000 && coloured > checked / 5);
        // locked and hand-edited chords stay exactly as they are
        ProgressionGenerator gen(5);
        auto g = base; auto original = gen.generate(g);
        original.chords[1].edited = true;
        std::array<bool, maxChords> lock {}; lock[0] = true;
        g.complexity = Complexity::full;
        const auto r = gen.recolor(original, g, lock);
        assert(r.chords[0].name == original.chords[0].name && r.chords[1].name == original.chords[1].name);
    }

    // Shape: inversion puts the third in the bass, octave moves everything.
    {
        auto c = p.chords[0];
        c.inversion = 1;
        auto inv = HarmonyEngine::rebuild(p.settings, c);
        assert(inv.name.find('/') != std::string::npos);
        c.inversion = 0; c.octave = 1;
        auto up = HarmonyEngine::rebuild(p.settings, c), plain = HarmonyEngine::rebuild(p.settings, p.chords[0]);
        assert(up.notes[0] == plain.notes[0] + 12);
        auto edited = p.chords[0]; edited.edited = true; edited.notes[0] = 30;
        assert(HarmonyEngine::rebuild(p.settings, edited).notes[0] == 30);   // hand edits stay
    }

    MidiOptions options;
    options.bpm = 128;
    options.velocity = 100;
    auto midi = MidiFile::bytes(extended, options);
    assert(midi.size() > 40);
    assert(std::string(midi.begin(), midi.begin() + 4) == "MThd");
    assert(be32(midi, 4) == 6);
    assert((midi[8] << 8 | midi[9]) == 0);
    assert((midi[10] << 8 | midi[11]) == 1);
    assert((midi[12] << 8 | midi[13]) == MidiFile::ppq);
    int expected = 0;
    for (int i = 0; i < extended.chordCount; ++i) expected += extended.chords[(size_t) i].noteCount;
    assert(countStatus(midi, 0x90) == expected);
    assert(countStatus(midi, 0x80) == expected);
    // layers: the bass alone is one note a chord, the chords alone the rest
    options.layer = Layer::bass;
    assert(countStatus(MidiFile::bytes(extended, options), 0x90) == extended.chordCount);
    options.layer = Layer::chords;
    assert(countStatus(MidiFile::bytes(extended, options), 0x90) == expected - extended.chordCount);
    // SEPARADO: format 1 with two tracks, the chords on channel 1 and the bass on channel 2
    options.layer = Layer::split;
    {
        const auto split = MidiFile::bytes(extended, options);
        assert((split[8] << 8 | split[9]) == 1 && (split[10] << 8 | split[11]) == 2);
        assert(countStatus(split, 0x90) == expected - extended.chordCount);
        assert(countStatus(split, 0x91) == extended.chordCount);
        const std::string text(split.begin(), split.end());
        assert(text.find("Acordes") != std::string::npos && text.find("Baixo") != std::string::npos);
        int bassNotes = 0;
        for (const auto& n : arrangeLoop(extended, options)) bassNotes += n.bass ? 1 : 0;
        assert(bassNotes == extended.chordCount);
    }
    options.layer = Layer::all;

    auto bass = MidiFile::basslineBytes(extended, options);
    assert(countStatus(bass, 0x90) == extended.chordCount);
    options.rhythm = MidiRhythm::humanize;
    auto humanized = MidiFile::bytes(extended, options);
    options.rhythm = MidiRhythm::strum;
    auto strummed = MidiFile::bytes(extended, options);
    options.rhythm = MidiRhythm::jazzComp;
    options.swing = 0.6;
    auto comp = MidiFile::bytes(extended, options);
    options.rhythm = MidiRhythm::straight; options.swing = 0.0; options.humanize = 2;
    auto loose = MidiFile::bytes(extended, options);
    assert(midi != humanized && humanized != strummed && strummed != comp && loose != midi);
    // every note of the arranged loop sits inside the loop
    for (const auto& n : arrangeLoop(extended, options)) assert(n.start >= -0.1 && n.start < loopBeats(extended));

    std::cout << "Chord Code core: all tests passed\n";
}
