// Exporta progressões REAIS do motor do Chord Code 2.0 (Source/Core) em JSON, pra animar em vídeo com dados verdadeiros.
// Compilar na raiz do repo:
//   g++ -std=c++20 -O2 -ISource/Core art-assets/07-codigo/ferramentas/exportar-progressoes.cpp Source/Core/Music.cpp Source/Core/Genres.cpp Source/Core/MidiFile.cpp -o /tmp/exportar
//   /tmp/exportar > art-assets/07-codigo/dados/progressoes-exemplo.json
#include "Music.h"
#include "Genres.h"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <string>
using namespace ccp;

static const char* noteNames[] { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };

static std::string roman(const Chord& c, int key) {
    static const char* numerals[] { "I","II","III","IV","V","VI","VII" };
    static const char* chromatic[] { "I","bII","II","bIII","III","IV","#IV","V","bVI","VI","bVII","VII" };
    std::string n = c.quality >= 0 ? chromatic[((c.root - key) % 12 + 12) % 12] : numerals[std::clamp(c.degree, 0, 6)];
    std::string s = c.name.substr(1);
    if (!s.empty() && (s[0] == '#' || s[0] == 'b')) s = s.substr(1);
    auto lower = [](std::string x) { for (auto& ch : x) ch = (char) std::tolower((unsigned char) ch); return x; };
    if (s.rfind("dim", 0) == 0 || s.rfind("m7b5", 0) == 0) return lower(n) + "°";
    if (!s.empty() && s[0] == 'm' && s.rfind("maj", 0) != 0) return lower(n);
    return n;
}

static std::string esc(const std::string& s) { std::string o; for (char ch : s) { if (ch == '"' || ch == '\\') o += '\\'; o += ch; } return o; }

int main() {
    struct Ex { const char* id; Style style; Mood mood; int key; ScaleType scale; int bars; int movement; Complexity cx; };
    const Ex list[] {
        { "pop-maior-4", Style::pop, Mood::hopeful, 0, ScaleType::major, 4, 2, Complexity::automatic },
        { "trap-sombrio-4", Style::trap, Mood::dark, 9, ScaleType::naturalMinor, 4, 2, Complexity::automatic },
        { "rnb-romantico-4", Style::rnb, Mood::romantic, 5, ScaleType::naturalMinor, 4, 3, Complexity::automatic },
        { "jazz-nostalgico-4", Style::jazz, Mood::nostalgic, 5, ScaleType::major, 4, 3, Complexity::full },
        { "house-divertido-4", Style::house, Mood::fun, 2, ScaleType::naturalMinor, 4, 2, Complexity::automatic },
        { "lofi-melancolico-4", Style::loFi, Mood::melancholic, 4, ScaleType::dorian, 4, 2, Complexity::rich },
        { "funk-br-4", Style::funkBrasileiro, Mood::aggressive, 7, ScaleType::naturalMinor, 4, 2, Complexity::automatic },
        { "cinematic-epico-8", Style::cinematic, Mood::epic, 2, ScaleType::naturalMinor, 8, 3, Complexity::automatic },
        { "neosoul-emocional-8", Style::neoSoul, Mood::emotional, 3, ScaleType::major, 8, 3, Complexity::full },
        { "padrao-2", Style::standard, Mood::standard, 0, ScaleType::naturalMinor, 2, 2, Complexity::automatic },
    };
    ProgressionGenerator gen(20261231);
    std::printf("{\n  \"gerado_por\": \"motor real do Chord Code 2.0 (Source/Core), semente 20261231\",\n");
    std::printf("  \"unidade_tempo\": \"tempos (4 por compasso)\",\n  \"notas\": \"numeros MIDI (60 = C4 / Dó central)\",\n  \"progressoes\": [\n");
    for (size_t e = 0; e < std::size(list); ++e) {
        const auto& x = list[e];
        GenerationSettings s; s.style = x.style; s.mood = x.mood; s.key = x.key; s.scale = x.scale; s.movement = x.movement; s.complexity = x.cx;
        const auto p = gen.generate(s, nullptr, {}, x.bars);
        std::printf("    {\n      \"id\": \"%s\", \"estilo\": \"%s\", \"vibe\": \"%s\", \"tom\": \"%s\", \"escala\": \"%s\", \"compassos\": %d,\n      \"acordes\": [\n",
                    x.id, esc(styleName(x.style)).c_str(), esc(moodName(x.mood)).c_str(), noteNames[x.key], esc(scaleName(x.scale)).c_str(), p.bars);
        for (int i = 0; i < p.chordCount; ++i) {
            const auto& c = p.chords[(size_t) i];
            std::printf("        { \"nome\": \"%s\", \"grau\": \"%s\", \"funcao\": \"%s\", \"inicio\": %.2f, \"duracao\": %.2f, \"transicao\": %s, \"notas\": [",
                        esc(c.name).c_str(), roman(c, x.key).c_str(), functionName(c.function), c.start, c.length, c.transition ? "true" : "false");
            for (int n = 0; n < c.noteCount; ++n) std::printf("%s%d", n ? ", " : "", c.notes[(size_t) n]);
            std::printf("] }%s\n", i + 1 < p.chordCount ? "," : "");
        }
        std::printf("      ]\n    }%s\n", e + 1 < std::size(list) ? "," : "");
    }
    std::printf("  ]\n}\n");
}
