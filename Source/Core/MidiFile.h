#pragma once
#include "Music.h"
#include <filesystem>
#include <vector>
namespace ccp {
// ARRANJO: how each chord is played. The first four are the original RITMO choices (saved sessions keep them).
enum class MidiRhythm { straight, humanize, strum, arpeggio, arpDown, arpUpDown, arpFast, pulse, popSync, offbeat, ballad,
 bassChord, trap, tamborzao, reggaeton, bossa, fingerpick, jazzComp, rnbGroove, afroGuitar, count };
const char* rhythmName(MidiRhythm);
// One note of an arranged chord, in beats from the chord's start.
struct ArrangedNote { double start; double length; int note; int velocity; bool bass {}; };   // bass: the chord's lowest note
std::vector<ArrangedNote> arrangeChord(const Chord&, MidiRhythm, double lengthBeats, int chordIndex, int velocity);
// HUMANIZAR 0..3: small timing, strum and velocity changes, the same every time for the same chord.
// swing moves off-beat eighths late (0 straight, 1 triplet). Applied after the groove.
void humanizeNotes(std::vector<ArrangedNote>&, int level, double swing, int chordIndex, double chordStart);
// Which notes go out: TUDO, ACORDES (without the bass), BAIXO (the bass alone) or SEPARADO: everything, with the
// bass apart (MIDI file with two tracks, Acordes and Baixo; MIDI OUT with the bass on channel 2).
enum class Layer { all, chords, bass, split, count };
void filterLayer(std::vector<ArrangedNote>&, const Chord&, Layer);
// Alternation of chord lengths, in pairs: LONGO-CURTO plays chord 1 for 1.5x and chord 2 for 0.5x the
// chosen duration (the loop keeps its total length), CURTO-LONGO the reverse.
enum class Groove { even, longShort, shortLong, count };
struct MidiOptions {int bpm{120};double beatsPerChord{1.0};int velocity{127};MidiRhythm rhythm{MidiRhythm::straight};Style style{Style::standard};Groove groove{Groove::even};
 int humanize{0};double swing{0.0};Layer layer{Layer::all};};
// 1.4 timing (fixed length per chord with LONGO-CURTO alternation): only used to bring old sessions into 2.0.
double legacyChordStartBeats(const MidiOptions&,int index);
double legacyChordLengthBeats(const MidiOptions&,int index);
// Every note of the loop as it plays (groove, humanize and layer applied), in beats from the loop start.
std::vector<ArrangedNote> arrangeLoop(const Progression&,const MidiOptions&);
class MidiFile {public:static constexpr int ppq=960;static std::vector<uint8_t>bytes(const Progression&,const MidiOptions&);static std::vector<uint8_t>basslineBytes(const Progression&,const MidiOptions&);static bool write(const Progression&,const std::filesystem::path&,const MidiOptions&);static bool writeBassline(const Progression&,const std::filesystem::path&,const MidiOptions&);};
}
