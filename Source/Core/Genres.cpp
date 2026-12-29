#include "Genres.h"

// Tokens (key-relative, so they work in any scale):
//   1..7      diatonic degree of the chosen scale (its colour comes from COMPLEXIDADE and the genre)
//   5s        a degree played as sus4 (7sus4 when rich)
//   I i ii iiø bII II bIII III iv IV #iv° V v bVI VI vi bVII I7
//             chromatic chords by root (semitones from the key) and family; when one is already in the
//             scale it is used as the diatonic chord and costs no TENSÃO
//   V/n ii/n dim/n sub/n
//             secondary dominant, its ii, passing diminished (half step below) and tritone substitute of degree n
namespace ccp {
namespace {
using R = MidiRhythm;

GenreProfile standardProfile() {
    GenreProfile p;
    p.major = { { "1|5|6|4", 3 }, { "1|6|4|5", 3 }, { "6|4|1|5", 3 }, { "2|5|1|1", 2 }, { "4|1|5|6", 2 }, { "1|4|6|5", 2 } };
    p.minor = { { "1|6|3|7", 3 }, { "1|4|6|5", 2 }, { "1|7|6|7", 2 }, { "1|4|7|3", 2 }, { "6|7|1|1", 2 } };
    p.cadences = { "4 5", "5", "6 5", "4" };
    p.chordsPerFourBars = 4.8; p.moves = { 2, 1.5, 1, 0.3 };
    p.twoBeatTransition = 0.6; p.iiVPairs = 0.2; p.alternationSteps = { 3, 5 };
    p.autoTension = 1; p.answerIsRepeat = 0.6; p.groove = R::straight;
    p.voiceCentre = 64; p.voiceSpan = 13; p.humanize = 1; p.swing = 0;
    return p;
}

GenreProfile make(Style s) {
    auto p = standardProfile();
    switch (s) {
        case Style::pop:
            p.major = { { "1|5|6|4", 5 }, { "6|4|1|5", 4 }, { "1|6|4|5", 4 }, { "1|4|6|5", 3 }, { "4|1|5|6", 3 }, { "1|5|4|4", 2 }, { "1|3|4|iv", 1 } };
            p.minor = { { "1|6|3|7", 4 }, { "6|7|1|1", 3 }, { "1|7|6|7", 2 }, { "1|4|6|7", 2 }, { "1|3|7|6", 2 } };
            p.cadences = { "4 5", "5s 5", "4", "6 5" };
            p.chordsPerFourBars = 4.7; p.moves = { 2, 1, 2, 0.2 }; p.twoBeatTransition = 0.7;
            p.alternationSteps = { 3, 5 }; p.autoTension = 1; p.answerIsRepeat = 0.7; p.groove = R::popSync;
            p.voiceCentre = 65; p.voiceSpan = 12; p.humanize = 1;
            break;
        case Style::trap:
            p.major = { { "1|5|6|4", 3 }, { "6|4|1|5", 3 }, { "1|6|4|4", 2 }, { "6|6|4|4", 2 } };
            p.minor = { { "1|6|3|7", 5 }, { "1|6|4|V", 4 }, { "1|1|6|6", 4 }, { "1|7|6|7", 3 }, { "1|4|6|5", 3 }, { "1|6|1|6", 3 },
                        { "1|3|7|6", 2 }, { "6|7|1|1", 2 }, { "1|4|1|V", 2 }, { "1|bII|1|bII", 1 }, { "1|1|4|4", 2 } };
            p.cadences = { "V", "7", "6", "4 V" };
            p.chordsPerFourBars = 4.2; p.moves = { 1, 2, 0.5, 0 }; p.twoBeatTransition = 0.8; p.iiVPairs = 0;
            p.alternationSteps = { 5, 6 }; p.autoTension = 1; p.answerIsRepeat = 0.8; p.groove = R::straight;
            p.voiceCentre = 68; p.voiceSpan = 10; p.humanize = 0;
            break;
        case Style::hipHop:
            p.major = { { "1|4|1|4", 2 }, { "2|5|1|1", 2 }, { "4|3|2|1", 2 }, { "2|1|2|1", 2 } };
            p.minor = { { "1|1|4|4", 3 }, { "1|6|1|6", 3 }, { "1|4|1|5", 2 }, { "1|7|6|7", 2 }, { "6|5|1|1", 2 }, { "1|4|7|3", 2 } };
            p.cadences = { "5", "7", "4 5", "6" };
            p.chordsPerFourBars = 4.3; p.moves = { 1, 2, 0.5, 0.3 }; p.alternationSteps = { 3, 5, 6 };
            p.autoTension = 1; p.answerIsRepeat = 0.8; p.groove = R::humanize;
            p.voiceCentre = 62; p.voiceSpan = 12; p.humanize = 2; p.swing = 0.35;
            break;
        case Style::rnb:
            p.major = { { "1|6|2|5", 4 }, { "4|3|6|2 5", 3 }, { "4|5|3|6", 3 }, { "1|3|4|4", 2 }, { "1 6|2 5|1 6|2 5", 2 }, { "4|4|1|1", 2 },
                        { "2|3|4|5", 2 }, { "4|iv|1|1", 2 }, { "1|I7|4|iv", 2 }, { "2|5|1|6", 3 } };
            p.minor = { { "1|4|7|3", 3 }, { "1|4|5|1", 2 }, { "iiø|V|1|1", 2 }, { "1|4|6|V", 2 }, { "1|IV|1|IV", 2 }, { "1|6|iiø|V", 2 } };
            p.cadences = { "2 5", "4 iv", "ii/2 V/2", "5s 5" };
            p.chordsPerFourBars = 6.0; p.moves = { 3, 1, 1, 1 }; p.twoBeatTransition = 0.75; p.iiVPairs = 0.35;
            p.alternationSteps = { 3, 1 }; p.autoTension = 2; p.answerIsRepeat = 0.6; p.groove = R::rnbGroove;
            p.voiceCentre = 64; p.voiceSpan = 15; p.humanize = 2; p.swing = 0.15;
            break;
        case Style::edm:
            p.major = { { "1|5|6|4", 4 }, { "6|4|1|5", 4 }, { "4|5|6|6", 3 }, { "4|5|3|6", 3 } };
            p.minor = { { "1|6|3|7", 5 }, { "1|4|6|7", 3 }, { "6|3|7|1", 2 }, { "6|7|1|1", 3 } };
            p.cadences = { "7", "4 5", "5" };
            p.chordsPerFourBars = 4.4; p.moves = { 2, 1, 1.5, 0 }; p.autoTension = 1; p.answerIsRepeat = 0.8; p.groove = R::pulse;
            p.voiceCentre = 66; p.voiceSpan = 12; p.humanize = 0;
            break;
        case Style::house:
            p.major = { { "1|6|4|5", 3 }, { "6|4|1|5", 3 }, { "2|5|1|1", 2 }, { "1|3|4|4", 2 }, { "4|5|6|6", 2 } };
            p.minor = { { "1|1|4|4", 3 }, { "1|7|6|7", 3 }, { "1|4|1|4", 3 }, { "1|6|7|1", 2 }, { "1|IV|1|IV", 3 }, { "1|6|3|7", 2 } };
            p.cadences = { "7", "4 5", "6 7" };
            p.chordsPerFourBars = 5.0; p.moves = { 1, 3, 0.5, 0.2 }; p.alternationSteps = { 3, 6 };
            p.autoTension = 1; p.answerIsRepeat = 0.8; p.groove = R::offbeat;
            p.voiceCentre = 66; p.voiceSpan = 9; p.humanize = 0;
            break;
        case Style::loFi:
            p.major = { { "2|5|1|6", 4 }, { "4|3|2|1", 3 }, { "4|iv|1|1", 3 }, { "1|6|2|5", 3 }, { "4|3|6|6", 2 } };
            p.minor = { { "1|4|7|3", 3 }, { "1|6|iiø|V", 2 }, { "4|7|1|6", 2 }, { "1|4|1|4", 2 } };
            p.cadences = { "2 5", "4 iv", "ii/2 V/2" };
            p.chordsPerFourBars = 5.2; p.moves = { 2.5, 1, 0.5, 1 }; p.iiVPairs = 0.3; p.alternationSteps = { 3, 1 };
            p.autoTension = 2; p.answerIsRepeat = 0.7; p.groove = R::strum;
            p.voiceCentre = 62; p.voiceSpan = 14; p.humanize = 2; p.swing = 0.45;
            break;
        case Style::phonk:
            p.major = { { "1|bII|1|bII", 2 }, { "6|5|1|1", 2 } };
            p.minor = { { "1|bII|1|bII", 4 }, { "1|6|bII|V", 3 }, { "1|1|6|bII", 3 }, { "1|4|bII|1", 2 }, { "1|6|4|V", 2 }, { "1|1|4|4", 2 } };
            p.cadences = { "bII", "V", "6 bII" };
            p.chordsPerFourBars = 4.2; p.moves = { 1, 2, 0, 0.3 }; p.alternationSteps = { 1, 5 };
            p.autoTension = 2; p.answerIsRepeat = 0.85; p.groove = R::straight;
            p.voiceCentre = 60; p.voiceSpan = 9; p.humanize = 0;
            break;
        case Style::indie:
            p.major = { { "1|3|4|4", 3 }, { "1|4|1|4", 2 }, { "1|5|6|4", 2 }, { "4|1|5|6", 2 }, { "1|iv|1|iv", 1 }, { "1|bVII|4|1", 2 } };
            p.minor = { { "1|3|7|4", 2 }, { "1|6|3|7", 2 }, { "1|7|4|4", 2 } };
            p.cadences = { "4", "iv", "5s 5", "bVII" };
            p.chordsPerFourBars = 4.6; p.moves = { 1.5, 1.5, 1.5, 0 }; p.autoTension = 1; p.groove = R::strum;
            p.voiceCentre = 64; p.voiceSpan = 14; p.humanize = 2;
            break;
        case Style::funkBrasileiro:
            p.major = { { "1|4|5|4", 2 }, { "1|6|4|5", 2 }, { "6|4|1|5", 2 } };
            p.minor = { { "1|1|6|6", 3 }, { "1|6|7|1", 4 }, { "1|4|5|1", 3 }, { "1|4|7|3", 2 }, { "1|7|6|7", 3 }, { "1|1|4|4", 2 }, { "1|6|1|7", 2 } };
            p.cadences = { "7", "V", "4 5" };
            p.chordsPerFourBars = 4.6; p.moves = { 1, 3, 0, 0 }; p.alternationSteps = { 6, 5, 3 };
            p.autoTension = 1; p.answerIsRepeat = 0.85; p.groove = R::tamborzao;
            p.voiceCentre = 64; p.voiceSpan = 9; p.humanize = 0;
            break;
        case Style::latin:
            p.major = { { "1|4|5|4", 3 }, { "2|5|1|1", 2 }, { "1|4|V/2|2 5", 2 } };
            p.minor = { { "1|4|V|1", 4 }, { "1|7|6|V", 3 }, { "1|4|7|3", 3 }, { "1|6|4|V", 2 } };
            p.cadences = { "V", "4 V", "6 V" };
            p.chordsPerFourBars = 5.0; p.moves = { 2.5, 1, 0.5, 0.3 }; p.autoTension = 1; p.groove = R::bossa;
            p.voiceCentre = 64; p.voiceSpan = 12; p.humanize = 1;
            break;
        case Style::cinematic:
            p.major = { { "1|II|4|1", 3 }, { "1|3|4|iv", 3 }, { "1|bVI|bVII|1", 3 }, { "4|1|5|6", 2 }, { "1|1|4|4", 2 } };
            p.minor = { { "1|6|3|7", 4 }, { "1|6|4|4", 3 }, { "1|1|6|6", 3 }, { "6|4|1|5", 2 }, { "1|7|6|5", 2 }, { "1|6|bII|V", 1 } };
            p.cadences = { "4", "iv", "6", "5s 5" };
            p.chordsPerFourBars = 3.6; p.moves = { 0.5, 1, 2, 0 }; p.autoTension = 1; p.answerIsRepeat = 0.4; p.groove = R::straight;
            p.voiceCentre = 62; p.voiceSpan = 22; p.humanize = 1;
            break;
        case Style::jazz:
            p.major = { { "2|5|1|1", 4 }, { "1|6|2|5", 4 }, { "3|6|2|5", 3 }, { "3|V/2|2|5", 3 }, { "1|V/2|2|5", 3 }, { "1|I7|4|iv", 2 },
                        { "2 5|1|2 5|1", 2 }, { "1|dim/2|2|5", 2 }, { "4|bVII|1|1", 2 }, { "2|sub/1|1|1", 2 } };
            p.minor = { { "iiø|V|1|1", 4 }, { "1|4|iiø|V", 3 }, { "1|6|iiø|V", 3 }, { "1|7|6|V", 2 }, { "1|1|iiø|V", 2 } };
            p.cadences = { "2 5", "ii/2 V/2", "sub/1", "3 V/2" };
            p.chordsPerFourBars = 6.8; p.moves = { 4, 0.5, 0.3, 1.5 }; p.twoBeatTransition = 0.9; p.iiVPairs = 0.55;
            p.alternationSteps = { 5, 2 }; p.autoTension = 3; p.answerIsRepeat = 0.5; p.groove = R::jazzComp;
            p.voiceCentre = 62; p.voiceSpan = 13; p.humanize = 2; p.swing = 0.66;
            break;
        case Style::reggaeton:
            p.major = { { "6|4|1|5", 4 }, { "1|5|6|4", 3 }, { "6|5|4|5", 2 } };
            p.minor = { { "1|6|3|7", 5 }, { "1|4|7|3", 4 }, { "6|7|1|1", 3 }, { "1|7|6|7", 2 }, { "1|6|4|V", 2 } };
            p.cadences = { "7", "V", "4 5" };
            p.chordsPerFourBars = 4.2; p.moves = { 1, 1.5, 0.5, 0 }; p.alternationSteps = { 5, 6 };
            p.autoTension = 1; p.answerIsRepeat = 0.85; p.groove = R::reggaeton;
            p.voiceCentre = 64; p.voiceSpan = 10; p.humanize = 0;
            break;
        case Style::afrobeats:
            p.major = { { "1|4|6|5", 4 }, { "2|5|1|1", 3 }, { "1|4|1|5", 3 }, { "4|5|1|6", 3 }, { "6|4|1|5", 2 }, { "2|3|4|4", 2 } };
            p.minor = { { "1|4|7|3", 3 }, { "1|7|6|7", 2 }, { "1|4|1|4", 3 }, { "1|6|7|1", 2 } };
            p.cadences = { "4 5", "2 5", "7" };
            p.chordsPerFourBars = 5.0; p.moves = { 1.5, 2.5, 0.3, 0.2 }; p.alternationSteps = { 3, 1 };
            p.autoTension = 1; p.answerIsRepeat = 0.8; p.groove = R::afroGuitar;
            p.voiceCentre = 66; p.voiceSpan = 11; p.humanize = 1; p.swing = 0.1;
            break;
        case Style::neoSoul:
            p.major = { { "4|3|2|1", 3 }, { "2|3|4|4", 2 }, { "1|4|3|6", 2 }, { "4|iv|3|6", 3 }, { "2|5|3|6", 2 }, { "4|3|ii/2 V/2|2", 2 } };
            p.minor = { { "1|4|1|4", 3 }, { "1|7|6|7", 2 }, { "4|7|1|1", 2 }, { "1|4|iiø|V", 2 } };
            p.cadences = { "2 5", "4 iv", "sub/1", "ii/2 V/2" };
            p.chordsPerFourBars = 6.0; p.moves = { 3, 1, 0.5, 1.2 }; p.iiVPairs = 0.4; p.alternationSteps = { 1, 3 };
            p.autoTension = 2; p.answerIsRepeat = 0.6; p.groove = R::strum;
            p.voiceCentre = 63; p.voiceSpan = 16; p.humanize = 3; p.swing = 0.3;
            break;
        default: break;
    }
    return p;
}
}

const GenreProfile& profileFor(Style s) {
    static const std::vector<GenreProfile> all = [] {
        std::vector<GenreProfile> v;
        for (int i = 0; i < (int) Style::count; ++i) v.push_back(make((Style) i));
        return v;
    }();
    const int i = (int) s;
    return all[(size_t) (i >= 0 && i < (int) all.size() ? i : 0)];
}

}
