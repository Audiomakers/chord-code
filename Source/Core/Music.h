#pragma once
#include <array>
#include <cstdint>
#include <deque>
#include <random>
#include <string>
#include <vector>

namespace ccp {
// 2.0: a loop of 2, 4 or 8 bars holds up to 16 chords (harmonic rhythm: alternation, transitions).
constexpr int maxChords=16;
constexpr int maxNotes=10;   // bass + upper voicing; ENORME uses up to 9
enum class ScaleType { major, naturalMinor, harmonicMinor, melodicMinor, dorian, phrygian, lydian, mixolydian, phrygianDominant, count };
// Indices are saved in sessions: new styles go at the end.
enum class Style { standard, pop, trap, hipHop, rnb, edm, house, loFi, phonk, indie, funkBrasileiro, latin, cinematic, jazz,
 reggaeton, afrobeats, neoSoul, count };
enum class Mood { standard, melancholic, emotional, atmospheric, fun, dark, romantic, nostalgic, hopeful, mysterious, tense, epic, aggressive, count };
// COMPLEXIDADE: which chord colours are used. FULL is SOFISTICADO (9ths, 11ths, 13ths); the old MUITO RICO doublings are RIQUEZA now.
enum class Complexity { simple, colorful, rich, full, automatic, count };
// TENSÃO: how far outside the scale the progression may go. STANDARD = what the genre usually does; NONE = only the scale.
enum class Tension { standard, soft, medium, high, none, count };
enum class Voicing { standard, closed, open, inverted, drop2, spread, count };
// Order is the menu order (Ed's picks, 22/11). Sessions saved before had the old 7 timbres (see setStateInformation).
// 27/12: ÓRGÃO, ORQUESTRA, METAIS and PAD ATMOSFERA gave their places to sounds of the Melody Code sets
// (warm pad of CRISTAL/VELUDO, stab of DEEP, strings of DRILL, pad of DARK TRAP); WURLITZER is the Melody one too.
enum class Timbre { piano, pianoCinema, pianoLofi, rhodes, rhodesSuitcase, wurlitzer, fmPiano, vibraphone, houseOrgan, warmPad,
 strings, deepStab, drillStrings, darkPad, junoPad, trapPad, synthwave, supersaw, sawStab,
 // 27/12: more keys; 28/12: the two repeats (a second supersaw, a piano house that sounded like the piano) became
 // chip sounds, and SUPERSAW is now the 14-voice EDM one (new ones go at the end: the index is saved in sessions)
 clav, bellKeys, chiptune, chipArp, gameBoy, count };
enum class ChordKind { triad, seventh, ninth, add9, sus2, sus4, dominant7, sixth, minorMajor7, sixthNinth, eleventh, count };
// Harmonic function, drawn as the chord's colour: tônica, subdominante, dominante.
enum class Function { tonic, subdominant, dominant };

struct Chord {
 int degree{};int root{};ChordKind kind{ChordKind::triad};std::array<int,maxNotes> notes{};int noteCount{3};int velocity{88};std::string name;int quality{-1};
 // Where the chord sits in the loop, in beats (4 per bar).
 double start{0.0};double length{4.0};
 Function function{Function::tonic};
 bool transition{};      // a chord the harmonic rhythm added to lead into the next one
 int form{-1};           // FORMA for this chord only (a Voicing), -1 = the global one
 int inversion{};        // 0 root position, 1 first, 2 second
 int octave{};           // -1, 0, +1
 bool edited{};          // notes changed by hand in the piano roll: kept as they are
};
// Chromatic chords (any root, outside the scale) carry a quality index; diatonic chords keep quality -1.
constexpr int chromaticQualityCount=23;
const char* chromaticQualitySuffix(int quality);
const std::vector<int>& chromaticQualityIntervals(int quality);
struct GenerationSettings {
 int key{};ScaleType scale{ScaleType::naturalMinor};Style style{Style::standard};Mood mood{Mood::standard};Complexity complexity{Complexity::automatic};
 Tension tension{Tension::standard};Voicing voicing{Voicing::standard};
 int movement{2};   // MOVIMENTO 0 PARADO, 1 LEVE, 2 NORMAL (what the genre does), 3 MUITO, 4 MÁXIMO
 int richness{1};   // RIQUEZA 0 ENXUTO, 1 NORMAL, 2 CHEIO, 3 ENORME
};
struct Progression {GenerationSettings settings{};std::array<Chord,maxChords> chords{};int chordCount{4};uint64_t identity{};int bars{4};};
inline double loopBeats(const Progression&p){return p.bars*4.0;}

// A chord the inspector offers in place of the selected one, with the reason in a few words.
struct Alternative { Chord chord; std::string reason; };

class HarmonyEngine {
public:
 static std::vector<int> scaleIntervals(ScaleType);static std::array<int,7> scaleNotes(int,ScaleType);
 static Chord buildChord(const GenerationSettings&,int,ChordKind,const Chord* previous=nullptr,int position=0);
 static Chord buildChromaticChord(const GenerationSettings&,int root,int quality,const Chord* previous=nullptr,int position=0);
 // Rebuilds a chord with new voice leading, keeping whether it is diatonic or chromatic, its place in the loop,
 // its FORMA, inversion and octave. A chord edited by hand keeps its notes.
 static Chord rebuild(const GenerationSettings&,const Chord&,const Chord* previous=nullptr,int position=0);
 // Resolved complexity (AUTOMÁTICO picks by style and mood).
 static Complexity resolve(const GenerationSettings&);
 static Function functionOf(const GenerationSettings&,const Chord&);
 static Progression transpose(const Progression&,int);static bool valid(const Progression&);static bool nameMatches(const Chord&);static int movement(const Chord&,const Chord&);
 // Re-voices every chord in order (after a setting changed), keeping the harmony and the timing.
 static void revoice(Progression&);
};
class ProgressionGenerator {
public:
 explicit ProgressionGenerator(uint32_t seed=std::random_device{}());
 // bars = 2, 4 or 8. Locked chords keep their place; when any is locked the harmonic rhythm of `current` is kept.
 Progression generate(const GenerationSettings&,const Progression* current=nullptr,const std::array<bool,maxChords>& locked={},int bars=4);
 // A sibling of the progression: same rhythm and phrase, some chords swapped for ones with the same job.
 Progression variation(const Progression&,const std::array<bool,maxChords>& locked={});
 // 4 -> 8 bars keeps the first four and writes an answer; 8 -> 4 or 4 -> 2 keeps the start.
 Progression resize(const Progression&,int bars);
 Progression regenerateChord(const Progression&,int);
 // A knob or option changed: every chord keeps its root, its base (major, minor, diminished, sus, dominant), its place
 // and length; only the colour (sevenths, ninths, sixths...) follows the new settings. Key and scale of the chords stay;
 // locked and hand-edited chords stay as they are. New harmony only comes from GERAR.
 Progression recolor(const Progression&,const GenerationSettings&,const std::array<bool,maxChords>& locked={});
 // Up to four chords that fit in place of chord `index` (simpler, same function, borrowed, richer, leading to the next).
 std::vector<Alternative> alternatives(const Progression&,int index) const;
private:
 struct Plan;
 uint64_t nextIdentity();uint64_t signature(const Progression&)const;bool recentlyUsed(uint64_t)const;void remember(const Progression&);
 Progression build(const GenerationSettings&,const Plan&)const;
 double score(const Progression&,double templateWeight)const;
 ChordKind chooseKind(const GenerationSettings&,int,int);
 std::mt19937 rng;uint64_t counter{1};std::deque<uint64_t>recentProgressions;std::array<std::deque<uint64_t>,maxChords>recentChordChoices;std::array<size_t,maxChords>chordCursor{};
};
const char* scaleName(ScaleType);const char* styleName(Style);const char* moodName(Mood);const char* complexityName(Complexity);const char* tensionName(Tension);const char* voicingName(Voicing);const char* timbreName(Timbre);
const char* functionName(Function);
}
