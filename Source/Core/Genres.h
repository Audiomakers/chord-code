#pragma once
// Chord Code 2.0 genre profiles: what makes a progression sound like each style.
// Templates are 4-bar loops written in scale degrees ("1".."7", diatonic to the chosen scale) and a few
// chromatic tokens (see Genres.cpp). Bars are separated by '|'; chords inside a bar by spaces (even split)
// or with ":beats" ("2:3 5:1").
#include "Music.h"
#include "MidiFile.h"
#include <string>
#include <vector>

namespace ccp {

struct Template { const char* bars; double weight; };

// How the harmonic rhythm is enriched when MOVIMENTO adds chords to a bar.
struct MoveWeights { double transition, alternation, suspension, passing; };

struct GenreProfile {
    std::vector<Template> major, minor;   // by the chosen scale's third
    std::vector<const char*> cadences;    // last-bar endings for the answer phrase (bars 5-8)
    double chordsPerFourBars;             // MOVIMENTO NORMAL: average chords in 4 bars (4 = one per bar)
    MoveWeights moves;
    double twoBeatTransition;             // share of transitions that take two beats (else one)
    double iiVPairs;                      // chance a transition becomes ii-V (needs TENSÃO MÉDIA or more)
    std::vector<int> alternationSteps;    // neighbour chords for alternation, in scale steps from the chord
    int autoTension;                      // TENSÃO AUTOMÁTICA: 0 scale only .. 3 anything
    double answerIsRepeat;                // 8 bars: chance the second half answers the first (A A') instead of a new phrase (A B)
    MidiRhythm groove;                    // GROOVE AUTOMÁTICO
    double voiceCentre, voiceSpan;        // register and spread of the upper voicing
    int humanize;                         // HUMANIZAR AUTOMÁTICO 0..3
    double swing;                         // 0 straight .. 1 full triplet swing (applied by the groove)
};

const GenreProfile& profileFor(Style);

}
