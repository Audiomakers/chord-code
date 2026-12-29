#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "LookAndFeel.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <set>
#include <tuple>

static void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

static void choice(ChordCodeProProcessor& processor, const char* id, int value) {
    auto* parameter = processor.apvts.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1((float) value));
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI initialise;
    try {
        constexpr int blockSize = 128;
        juce::AudioBuffer<float> audio(2, blockSize);
        juce::MidiBuffer midi;
        if (argc > 2 && juce::String(argv[1]) == "timbres") {
            // one WAV per timbre (two fixed chords) to compare how alike the timbres sound
            juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]);
            folder.createDirectory();
            const int chords[2][4] { { 48, 52, 55, 59 }, { 45, 52, 55, 60 } };
            for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
                auto synthOwner = std::make_unique<PreviewSynth>(); auto& synth = *synthOwner; synth.prepare(44100.0, blockSize); synth.setTimbre((ccp::Timbre) timbre);
                juce::AudioBuffer<float> all(2, 44100 * 4);
                int at = 0;
                for (const auto& chord : chords) {
                    midi.clear();
                    for (int n : chord) midi.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8) 110), 0);
                    for (int block = 0; block < 44100 * 2 / blockSize; ++block) {
                        audio.clear(); synth.render(audio, midi); midi.clear();
                        if (block == 44100 * 3 / 2 / blockSize) for (int n : chord) midi.addEvent(juce::MidiMessage::noteOff(1, n), 0);
                        for (int ch = 0; ch < 2; ++ch) all.copyFrom(ch, at, audio, ch, 0, blockSize);
                        at += blockSize;
                    }
                }
                auto file = folder.getChildFile(juce::String(timbre).paddedLeft('0', 2) + ".wav");
                file.deleteFile();
                juce::WavAudioFormat wav;
                std::unique_ptr<juce::AudioFormatWriter> w(wav.createWriterFor(new juce::FileOutputStream(file), 44100.0, 2, 16, {}, 0));
                if (w) w->writeFromAudioSampleBuffer(all, 0, at);
                std::cout << timbre << " " << ccp::timbreName((ccp::Timbre) timbre) << std::endl;
            }
            return 0;
        }
        if (argc > 1 && juce::String(argv[1]) == "loudness") {
            // per timbre and complexity: RMS (dB) of generated progressions and the deepest limiter gain reduction
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(44100.0, blockSize);
            for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
                std::cout << ccp::timbreName((ccp::Timbre) timbre);
                for (int complexity = 0; complexity < 4; ++complexity) {
                    choice(processor, "complexity", complexity);
                    double sum = 0; long n = 0; float worst = 1.0f;
                    for (int round = 0; round < 6; ++round) {
                        processor.generate();
                        const auto prog = processor.getProgression();
                        auto synthOwner = std::make_unique<PreviewSynth>(); auto& synth = *synthOwner; synth.prepare(44100.0, blockSize); synth.setTimbre((ccp::Timbre) timbre);
                        midi.clear();
                        for (int c = 0; c < prog.chordCount; ++c) {
                            const auto& chord = prog.chords[(size_t) c];
                            for (int k = 0; k < chord.noteCount; ++k) midi.addEvent(juce::MidiMessage::noteOn(1, chord.notes[(size_t) k], (juce::uint8) 127), 0);
                            for (int block = 0; block < 44100 / blockSize; ++block) {
                                audio.clear(); synth.render(audio, midi); midi.clear();
                                for (int i = 0; i < blockSize; ++i) { const double x = audio.getSample(0, i); sum += x * x; ++n; }
                            }
                            for (int k = 0; k < chord.noteCount; ++k) midi.addEvent(juce::MidiMessage::noteOff(1, chord.notes[(size_t) k]), 0);
                        }
                        worst = std::min(worst, synth.takeMinLimiterGain());
                    }
                    std::cout << "  |  " << juce::String(juce::Decibels::gainToDecibels(std::sqrt(sum / (double) n)), 1)
                              << " dB rms, lim " << juce::String(juce::Decibels::gainToDecibels(worst), 1);
                }
                std::cout << std::endl;
            }
            return 0;
        }
        if (argc > 1 && juce::String(argv[1]) == "levels") {
            // RMS of a C major triad over its first second, before normalisation (to tune normalisationGain).
            for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
                auto synthOwner = std::make_unique<PreviewSynth>(); auto& synth = *synthOwner; synth.prepare(44100.0, blockSize); synth.setTimbre((ccp::Timbre) timbre);
                midi.clear();
                for (int note : { 60, 64, 67 }) midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 88), 0);
                double sum = 0; int n = 0;
                for (int block = 0; block < 44100 / blockSize; ++block) {
                    audio.clear(); synth.render(audio, midi); midi.clear();
                    for (int i = 0; i < blockSize; ++i) { const double x = audio.getSample(0, i); sum += x * x; ++n; }
                }
                std::cout << ccp::timbreName((ccp::Timbre) timbre) << " rms " << std::sqrt(sum / n) << std::endl;
            }
            return 0;
        }
        for (double rate : { 44100.0, 48000.0, 96000.0 }) {
            for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
                std::cout << "Transition: " << rate << " Hz, timbre " << timbre << std::endl;
                auto synthOwner = std::make_unique<PreviewSynth>(); auto& synth = *synthOwner;
                synth.prepare(rate, blockSize);
                synth.setTimbre((ccp::Timbre) timbre);
                midi.clear();
                for (int note : { 60, 64, 67 }) midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 100), 0);
                for (int block = 0; block < 87; ++block) {
                    audio.clear(); synth.render(audio, midi); midi.clear();
                }
                const float previous = audio.getSample(0, blockSize - 1);
                float naturalStep = 0.0f;   // bright timbres move this much between samples on their own
                for (int i = 1; i < blockSize; ++i) naturalStep = juce::jmax(naturalStep, std::abs(audio.getSample(0, i) - audio.getSample(0, i - 1)));
                synth.allNotesOff();
                for (int note : { 62, 65, 69 }) midi.addEvent(juce::MidiMessage::noteOn(1, note, (juce::uint8) 100), 0);
                audio.clear(); synth.render(audio, midi); midi.clear();
                require(std::abs(audio.getSample(0, 0) - previous) < juce::jmax(0.035f, naturalStep * 1.5f), "Discontinuity at chord switch");
                synth.allNotesOff();
                // long reverbs and echoes (PAD ATMOSFERA, ÓRGÃO) ring for a while
                for (int block = 0; block < (int) (rate * 20.0 / blockSize); ++block) {
                    audio.clear(); synth.render(audio, midi);
                    for (int i = 0; i < blockSize; ++i)
                        require(std::isfinite(audio.getSample(0, i)), "Non-finite audio");
                }
                if (audio.getMagnitude(0, blockSize) >= 0.00001f) std::cout << "  tail " << audio.getMagnitude(0, blockSize) << std::endl;
                require(audio.getMagnitude(0, blockSize) < 0.00001f, "Audio did not settle to silence");
            }
        }
        for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(48000, blockSize);
            choice(processor, "timbre", timbre);
            processor.audition(2);
            for (int block = 0; block < 100; ++block) processor.processBlock(audio, midi);
            require(processor.activeChord() == 2, "Card cleared before the release finished");
            for (int block = 0; block < 600; ++block) processor.processBlock(audio, midi);
            require(processor.activeChord() == -1, "Card remained active after silence");
            processor.audition(0);
            auto block1 = [&] { juce::MidiBuffer none; processor.processBlock(audio, none); };   // MIDI OUT must not loop back as input
            for (int block = 0; block < 70; ++block) block1();
            processor.audition(1); block1();
            require(processor.activeChord() == 1, "New chord did not become active");
            processor.stopPreview(); block1();
            require(processor.activeChord() == -1, "Stop must clear the highlight at once");
            block1();
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "STOP must silence at once, tails included");
        }
        // Nothing sounds without play; STOP releases everything, also a chord cut short by another one or by play.
        {
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(48000, blockSize);
            std::array<int, 128> balance {};
            auto run = [&](int blocks) {
                for (int block = 0; block < blocks; ++block) {
                    juce::MidiBuffer out; processor.processBlock(audio, out);
                    for (const auto m : out) { const auto& msg = m.getMessage(); if (msg.isNoteOn()) ++balance[(size_t) msg.getNoteNumber()]; else if (msg.isNoteOff()) balance[(size_t) msg.getNoteNumber()] = 0; }
                }
            };
            processor.applyFxPreset(4);   // reverb, delay and chorus on: still silent without play
            run(200);
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "Sound without play");
            for (int t = 0; t < (int) ccp::Timbre::count; ++t) { choice(processor, "timbre", t); run(3); require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "Changing the timbre made sound"); }
            choice(processor, "complexity", 2); processor.rebuildForSettings(); choice(processor, "voicing", 2); processor.revoiceForSettings(); run(20);
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "Changing a setting made sound");
            processor.audition(0); run(5); processor.audition(1); run(5); processor.playSequence(); run(300);
            processor.audition(2); run(3); processor.playSequence(); run(500);
            processor.stopPreview(); run(2);
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "STOP left sound");
            for (int n = 0; n < 128; ++n) require(balance[(size_t) n] == 0, "A note was left on after STOP");
            run(400);
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "Sound came back after STOP");
        }
        // Transport: cue from a chord, STOP returns to the cue, STOP again returns to the start.
        {
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(48000, blockSize);
            auto run = [&](int blocks) { for (int block = 0; block < blocks; ++block) { juce::MidiBuffer none; processor.processBlock(audio, none); } };
            processor.generate(); run(2);
            processor.cueTo(8.0); run(2);
            require(std::abs(processor.playPosition() - 8.0) < 1.0e-6, "Cue did not move the cursor");
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "Cue made sound while stopped");
            processor.togglePlay(); run(1);
            require(processor.isSequencePlaying() && std::abs(processor.playPosition() - 8.0) < 0.1, "Play did not start at the cue");
            run(200);
            require(processor.playPosition() > 8.1, "Playhead did not move");
            processor.cueTo(2.0); run(1);
            require(std::abs(processor.playPosition() - 2.0) < 0.1, "Clicking a chord while playing did not jump");
            run(100);
            processor.stopButton(); run(2);
            require(! processor.isSequencePlaying() && std::abs(processor.playPosition() - 2.0) < 1.0e-6, "STOP did not return to where play started");
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "STOP left the FX tail");
            processor.stopButton(); run(1);
            require(processor.playPosition() == 0.0, "Second STOP did not return to the start");
        }
        // Editing while playing (split, remove, history, bars): the loop keeps going and STOP leaves nothing on.
        {
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(48000, blockSize);
            std::array<int, 128> balance {};
            auto run = [&](int blocks) {
                for (int block = 0; block < blocks; ++block) {
                    juce::MidiBuffer out; processor.processBlock(audio, out);
                    for (const auto m : out) { const auto& msg = m.getMessage(); if (msg.isNoteOn()) ++balance[(size_t) msg.getNoteNumber()]; else if (msg.isNoteOff()) balance[(size_t) msg.getNoteNumber()] = 0; }
                }
            };
            processor.generate(); processor.generate();
            processor.cueTo(12.0); processor.playSequence(); run(50);
            processor.splitChord(0); run(80);
            processor.removeChord(1); run(80);
            processor.restoreHistory(0); run(80);
            processor.setBars(2); run(120);
            const double L = ccp::loopBeats(processor.getProgression());
            require(processor.isSequencePlaying() && processor.playPosition() >= 0.0 && processor.playPosition() < L, "Loop lost its place after an edit");
            processor.audition(1); run(20);
            processor.playSequence(); run(60);
            processor.stopButton(); run(2);
            require(audio.getMagnitude(0, blockSize) < 1.0e-6f, "STOP left sound after edits");
            for (int n = 0; n < 128; ++n) require(balance[(size_t) n] == 0, "A note was left on after edits and STOP");
            require(processor.playPosition() < L, "Cue past the end of a shorter loop");
        }
        auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
        processor.prepareToPlay(48000, blockSize);
        choice(processor, "rhythm", 0); choice(processor, "humanize", 0);
        for (int bars : { 4, 8 }) {
            processor.setBars(bars);
            const auto progression = processor.getProgression();
            require(progression.bars == bars, "Loop size not applied");
            const auto options = processor.midiOptions();
            const auto bytes = ccp::MidiFile::bytes(progression, options);
            juce::MemoryInputStream stream(bytes.data(), bytes.size(), false);
            juce::MidiFile file;
            require(file.readFrom(stream), "Invalid MIDI export");
            int expected = 0, noteOns = 0;
            for (int i = 0; i < progression.chordCount; ++i) expected += progression.chords[(size_t) i].noteCount;
            for (int track = 0; track < file.getNumTracks(); ++track)
                for (auto* event : *file.getTrack(track)) if (event->message.isNoteOn()) ++noteOns;
            require(noteOns == expected, "MIDI export omitted chords");
            // PLAY: the loop goes out as MIDI (MIDI OUT) and loops until stopped
            processor.playSequence();
            int sent = 0;
            const int loopBlocks = (int) (bars * 4 * 0.5 * 48000 / blockSize);
            for (int block = 0; block < loopBlocks + 600; ++block) {
                juce::MidiBuffer out;
                processor.processBlock(audio, out);
                for (const auto m : out) if (m.getMessage().isNoteOn() && block < loopBlocks) ++sent;
            }
            require(sent == expected, "MIDI OUT did not send every note of the loop once");
            require(processor.activeChord() >= 0 && processor.isSequencePlaying(), "Sequence should loop until stopped");
            processor.generate(); processor.processBlock(audio, midi);
            require(processor.activeChord() == 0 && processor.isSequencePlaying(), "New chords should restart the loop");
            processor.stopPreview();
            for (int block = 0; block < 600; ++block) processor.processBlock(audio, midi);
            require(processor.activeChord() == -1 && !processor.isSequencePlaying(), "Sequence did not stop");
        }
        {   // SEPARADO: the bass goes out on channel 2, the chords on 1, and STOP releases both
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;
            processor.prepareToPlay(48000.0, blockSize);
            choice(processor, "bpmSync", 0);
            choice(processor, "layer", 3);
            const auto p = processor.getProgression();
            int chordNotes = 0;
            for (int i = 0; i < p.chordCount; ++i) chordNotes += p.chords[(size_t) i].noteCount;
            processor.playSequence();
            const int loopBlocks = (int) (ccp::loopBeats(p) * 0.5 * 48000 / blockSize);
            int ch1 = 0, ch2 = 0;
            std::set<int> held1, held2;
            for (int block = 0; block < loopBlocks; ++block) {
                juce::MidiBuffer out;
                processor.processBlock(audio, out);
                for (const auto m : out) {
                    const auto& msg = m.getMessage();
                    auto& held = msg.getChannel() == 2 ? held2 : held1;
                    if (msg.isNoteOn()) { (msg.getChannel() == 2 ? ch2 : ch1)++; held.insert(msg.getNoteNumber()); }
                    else if (msg.isNoteOff()) held.erase(msg.getNoteNumber());
                }
            }
            require(ch2 > 0 && ch1 > 0 && ch1 + ch2 >= chordNotes, "SEPARADO: bass not on channel 2");
            processor.stopPreview();
            for (int block = 0; block < 50; ++block) {
                juce::MidiBuffer out;
                processor.processBlock(audio, out);
                for (const auto m : out) {
                    const auto& msg = m.getMessage();
                    if (msg.isNoteOff()) (msg.getChannel() == 2 ? held2 : held1).erase(msg.getNoteNumber());
                }
            }
            require(held1.empty() && held2.empty(), "SEPARADO: STOP left notes on");
            const auto link = processor.linkState();
            require(! link.bassLine.empty() && link.bassLine.front().note == link.chords.front().bass, "LINK bass line");
        }
        // MIDI OUT off: nothing goes to the DAW
        {
            choice(processor, "midiOut", 0);
            processor.playSequence();
            int sent = 0;
            for (int block = 0; block < 400; ++block) { juce::MidiBuffer out; processor.processBlock(audio, out); sent += out.getNumEvents(); }
            require(sent == 0, "MIDI OUT off still sends");
            processor.stopPreview(); processor.processBlock(audio, midi);
            choice(processor, "midiOut", 1);
        }
        // SYNC: with the DAW playing, the loop follows its timeline (ppq), bar for bar.
        {
            struct Head final : juce::AudioPlayHead {
                double ppq {}; bool playing { true };
                juce::Optional<PositionInfo> getPosition() const override {
                    PositionInfo info; info.setBpm(120.0); info.setPpqPosition(ppq); info.setIsPlaying(playing);
                    return info;
                }
            } head;
            processor.setBars(4);
            processor.setPlayHead(&head);
            const auto prog = processor.getProgression();
            const int last = prog.chordCount - 1;
            head.ppq = 16.0 + prog.chords[(size_t) last].start;   // second pass of the loop, last chord
            juce::MidiBuffer out;
            processor.processBlock(audio, out);
            require(processor.isHostDriving() && processor.activeChord() == last, "SYNC did not follow the DAW position");
            require(std::abs(processor.playPosition() - prog.chords[(size_t) last].start) < 1e-6, "SYNC position");
            int ons = 0; for (const auto m : out) if (m.getMessage().isNoteOn()) { ++ons; require(m.samplePosition == 0, "Note not on the beat"); }
            require(ons > 0, "SYNC did not play the chord at its beat");
            head.playing = false;
            juce::MidiBuffer stop;
            processor.processBlock(audio, stop);
            int offs = 0; for (const auto m : stop) offs += m.getMessage().isNoteOff();
            require(offs >= ons && !processor.isSequencePlaying(), "Stopping the DAW left notes on");
            processor.setPlayHead(nullptr);
        }
        // WAV export: valid 24-bit stereo file, exactly one loop long, normalised, every timbre and some grooves.
        for (int timbre = 0; timbre < (int) ccp::Timbre::count; ++timbre) {
            for (int rhythm : { 0, 2, (int) ccp::MidiRhythm::jazzComp, (int) ccp::MidiRhythm::count }) {
                choice(processor, "timbre", timbre);
                choice(processor, "rhythm", rhythm);
                juce::MemoryBlock wavData;
                require(processor.renderWav(wavData), "WAV render failed");
                juce::WavAudioFormat format;
                std::unique_ptr<juce::AudioFormatReader> reader(format.createReaderFor(new juce::MemoryInputStream(wavData, false), true));
                require(reader != nullptr, "WAV unreadable");
                require(reader->numChannels == 2 && reader->bitsPerSample == 24 && (int) reader->sampleRate == 44100, "WAV format");
                const auto options = processor.midiOptions();
                const auto expected = (juce::int64) std::llround(44100.0 * 60.0 / options.bpm * ccp::loopBeats(processor.getProgression()));
                require(reader->lengthInSamples == expected, "WAV is not exactly one loop long");
                juce::AudioBuffer<float> wavAudio(2, (int) reader->lengthInSamples);
                reader->read(&wavAudio, 0, wavAudio.getNumSamples(), 0, true, true);
                const float peak = wavAudio.getMagnitude(0, wavAudio.getNumSamples());
                require(peak > 0.85f && peak < 0.9f, "WAV not normalised to -1 dBFS");
                for (int c = 0; c < 2; ++c)
                    for (int i = 0; i < wavAudio.getNumSamples(); ++i)
                        require(std::isfinite(wavAudio.getSample(c, i)), "Non-finite WAV sample");
            }
        }
        choice(processor, "timbre", 0);
        choice(processor, "rhythm", 0);

        // Editing: boundaries, notes, shape, split and remove keep a valid loop.
        {
            auto before = processor.getProgression();
            processor.moveBoundary(0, before.chords[1].start + 0.5);
            require(ccp::HarmonyEngine::valid(processor.getProgression()), "Boundary move broke the loop");
            processor.setChordNotes(0, { 48, 60, 64, 67, 71 });
            const auto edited = processor.getProgression().chords[0];
            require(edited.edited && edited.noteCount == 5 && edited.name == "Cmaj7", "Edited notes not kept or misnamed");
            processor.setChordShape(1, (int) ccp::Voicing::drop2, 1, 0);
            require(processor.getProgression().chords[1].inversion == 1, "Shape not kept");
            const int n = processor.getProgression().chordCount;
            processor.splitChord(0);
            require(processor.getProgression().chordCount == n + 1 && ccp::HarmonyEngine::valid(processor.getProgression()), "Split");
            processor.removeChord(1);
            require(processor.getProgression().chordCount == n && ccp::HarmonyEngine::valid(processor.getProgression()), "Remove");
            require(!processor.alternatives(1).empty(), "No alternatives");
        }

        // Chord detection from played notes.
        {
            ccp::GenerationSettings s; s.key = 0; s.scale = ccp::ScaleType::major;
            auto named = [&](std::vector<int> notes) { return ChordCodeProProcessor::chordFromNotes(s, notes).name; };
            require(named({ 60, 64, 67 }) == "C", "detect C");
            require(named({ 57, 60, 64 }) == "Am", "detect Am");
            require(named({ 64, 67, 72 }) == "C/E", "detect C/E");
            require(named({ 55, 59, 62, 65 }) == "G7", "detect G7");
            require(named({ 62, 65, 69, 72 }) == "Dm7", "detect Dm7");
            require(named({ 60, 64, 67, 71 }) == "Cmaj7", "detect Cmaj7");
            require(named({ 69 }) == "Am", "single note -> scale chord");
            require(ChordCodeProProcessor::chordFromNotes(s, { 60, 64, 67, 71, 74, 77 }).noteCount <= ccp::maxNotes, "max notes");
        }

        // MIDI keyboard: chord modes turn one key into a chord; capture fills and locks a slot.
        {
            auto keysOwner = std::make_unique<ChordCodeProProcessor>(); auto& keys = *keysOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            keys.prepareToPlay(48000, blockSize);
            choice(keys, "key", 0); choice(keys, "scale", 0); choice(keys, "complexity", 0);
            choice(keys, "keyMode", 1);
            juce::MidiBuffer in;
            in.addEvent(juce::MidiMessage::noteOn(1, 62, (juce::uint8) 100), 0);   // D -> Dm
            audio.clear(); keys.processBlock(audio, in);
            for (int block = 0; block < 40; ++block) { juce::MidiBuffer none; keys.processBlock(audio, none); }
            require(audio.getMagnitude(0, blockSize) > 0.001f, "Chord mode is silent");

            keys.armCapture(1);
            require(keys.armedSlot() == 1, "Slot not armed");
            juce::MidiBuffer press;
            press.addEvent(juce::MidiMessage::noteOn(1, 67, (juce::uint8) 100), 0);  // G -> G
            keys.processBlock(audio, press);
            require(keys.applyPendingCapture(), "Capture not applied (chord mode)");
            require(keys.getProgression().chords[1].name == "G" && keys.isLocked(1), "Captured chord wrong or not locked");
            // The recorded chord sits in the octave that was played, an octave apart for keys an octave apart.
            for (int octave : { 0, 1, -1 }) {
                keys.armCapture(1);
                juce::MidiBuffer up;
                up.addEvent(juce::MidiMessage::noteOn(1, 67 + 12 * octave, (juce::uint8) 100), 0);
                keys.processBlock(audio, up);
                require(keys.applyPendingCapture(), "Capture not applied (octave)");
                const auto& c = keys.getProgression().chords[1];
                require(std::abs(c.notes[0] - (67 + 12 * octave)) <= 6, "Captured chord in another octave");
                juce::MidiBuffer upOff; upOff.addEvent(juce::MidiMessage::noteOff(1, 67 + 12 * octave), 0);
                keys.processBlock(audio, upOff);
            }

            choice(keys, "keyMode", 0);
            keys.armCapture(2);
            juce::MidiBuffer chordOn, chordOff;
            for (int n : { 57, 60, 64, 67 }) chordOn.addEvent(juce::MidiMessage::noteOn(1, n, (juce::uint8) 90), 0);
            keys.processBlock(audio, chordOn);
            require(!keys.applyPendingCapture(), "Capture finished before release");
            for (int n : { 57, 60, 64, 67 }) chordOff.addEvent(juce::MidiMessage::noteOff(1, n), 0);
            keys.processBlock(audio, chordOff);
            require(keys.applyPendingCapture(), "Capture not applied (notes mode)");
            require(keys.getProgression().chords[2].name == "Am7", "Played chord not detected as Am7");
            require(keys.getProgression().chords[2].notes[0] == 57, "Played voicing not kept");
            keys.armCapture(3); keys.armCapture(3);
            require(keys.armedSlot() == -1, "Second click should disarm");
        }

        // Reference beat: every pattern makes sound, stays finite, loops the preview.
        for (int beat = 1; beat < DrumMachine::patternCount; ++beat) {
            ChordCodeProProcessor beatProcessor;
            beatProcessor.prepareToPlay(48000, blockSize);
            choice(beatProcessor, "beat", beat);
            beatProcessor.playSequence();
            float loudest = 0.0f;
            const int blocks = 4 * 2 * 48000 / blockSize + 200;   // longer than one pass of the loop
            for (int block = 0; block < blocks; ++block) {
                beatProcessor.processBlock(audio, midi);
                for (int i = 0; i < blockSize; ++i) require(std::isfinite(audio.getSample(0, i)), "Beat produced NaN");
                loudest = juce::jmax(loudest, audio.getMagnitude(0, blockSize));
            }
            require(loudest > 0.05f && loudest < 1.5f, "Beat level");
            require(beatProcessor.activeChord() >= 0, "Preview with beat should loop");
            beatProcessor.stopPreview(); beatProcessor.processBlock(audio, midi);
        }

        processor.toggleLock(0);
        juce::MemoryBlock state; processor.getStateInformation(state);
        auto restoredOwner = std::make_unique<ChordCodeProProcessor>(); auto& restored = *restoredOwner;   // on the heap: the processor is big for the 1 MB Windows stack
        restored.setStateInformation(state.getData(), (int) state.getSize());
        require(state.getSize() > 0, "Session state was not serialized");
        require(processor.getName() == "Chord Code", "Incorrect product name");
        if (argc > 1) {
            juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]);
            folder.createDirectory();
            auto save = [&](juce::Component& component, const char* name) {
                const char* scaleEnv = std::getenv("CC_SNAPSHOT_SCALE");   // marketing kits render at 3x or 4x
                const float snapshotScale = scaleEnv != nullptr ? (float) std::atof(scaleEnv) : 2.0f;
                auto image = component.createComponentSnapshot(component.getLocalBounds(), true, snapshotScale);
                juce::FileOutputStream output(folder.getChildFile(name));
                require(output.openedOk() && juce::PNGImageFormat().writeImageToStream(image, output), "Snapshot failed");
            };
            // showcase: genres with their own harmonic rhythm, playing, the playhead mid-loop
            for (auto [style, mood, name] : { std::tuple { ccp::Style::rnb, ccp::Mood::romantic, "interface-rnb.png" },
                                              std::tuple { ccp::Style::jazz, ccp::Mood::nostalgic, "interface-jazz.png" },
                                              std::tuple { ccp::Style::trap, ccp::Mood::dark, "interface-trap.png" } }) {
                auto showOwner = std::make_unique<ChordCodeProProcessor>(); auto& show = *showOwner;   // on the heap: the processor is big for the 1 MB Windows stack
                show.prepareToPlay(48000, blockSize);
                choice(show, "style", (int) style); choice(show, "mood", (int) mood); choice(show, "movement", 3);
                choice(show, "key", style == ccp::Style::trap ? 9 : 5);
                choice(show, "scale", style == ccp::Style::jazz ? 0 : (int) ccp::ScaleType::naturalMinor);
                choice(show, "bpmSync", 0); choice(show, "manualBpm", 92);
                show.generate();
                show.playSequence();
                for (int block = 0; block < (int) (9.3 * 60.0 / 92.0 * 48000 / blockSize); ++block) show.processBlock(audio, midi);
                auto ed = std::unique_ptr<juce::AudioProcessorEditor>(show.createEditor());
                save(*ed, name);
                if (style == ccp::Style::rnb) {   // the FX page with a preset
                    show.applyFxPreset(1);
                    for (int block = 0; block < 40; ++block) show.processBlock(audio, midi);
                    if (auto* proEditor = dynamic_cast<ChordCodeProEditor*>(ed.get())) { proEditor->showFxPage(true); save(*ed, "interface-fx.png"); }
                    require(audio.getMagnitude(0, blockSize) > 1.0e-4f, "FX preset silenced the loop");
                }
            }
            auto editor = std::unique_ptr<juce::AudioProcessorEditor>(processor.createEditor());
            save(*editor, "interface.png");
            require(editor->isResizable(), "Editor is not resizable");
            {   // 8 chords (scroll bar), TOM and ESCALA on AUTOMÁTICO, a locked option, MUITO RICO
                auto eightOwner = std::make_unique<ChordCodeProProcessor>(); auto& eight = *eightOwner;   // on the heap: the processor is big for the 1 MB Windows stack
                eight.prepareToPlay(48000, blockSize);
                choice(eight, "key", 12); choice(eight, "scale", (int) ccp::ScaleType::count);
                choice(eight, "complexity", (int) ccp::Complexity::full);
                eight.toggleOptionLock(2);
                eight.generate();
                eight.setBars(8);
                auto ed8 = std::unique_ptr<juce::AudioProcessorEditor>(eight.createEditor());
                save(*ed8, "interface-8.png");
            }
            for (int width : { 840, 1680 }) {
                editor->setSize(width, juce::roundToInt(width * 990.0 / 1600.0));
                save(*editor, (juce::String("interface-") + juce::String(width) + ".png").toRawUTF8());
            }
            {
                SettingsPanel::Model model;
                model.isSynced = [] { return false; };
                model.manualBpm = [] { return 120; };
                model.hostBpm = [] { return 120; };
                model.setSynced = [](bool) {};
                model.setManualBpm = [](int) {};
                model.licenseEmail = [] { return juce::String("cliente@exemplo.com"); };
                model.updateAvailable = [] { return false; };
                model.windowScale = [] { return 1.0f; };
                SettingsPanel panel(model);
                save(panel, "settings.png");
            }
            if (argc > 2) {
                juce::MemoryBlock wavData;
                require(processor.renderWav(wavData), "WAV render failed");
                folder.getChildFile("progressao.wav").replaceWithData(wavData.getData(), wavData.getSize());
                // Preview with each reference beat, two passes of the loop.
                for (int beat = 1; beat < DrumMachine::patternCount; ++beat) {
                    auto demoOwner = std::make_unique<ChordCodeProProcessor>(); auto& demo = *demoOwner;   // on the heap: the processor is big for the 1 MB Windows stack
                    demo.prepareToPlay(44100, blockSize);
                    choice(demo, "beat", beat);
                    choice(demo, "bpmSync", 0);
                    choice(demo, "manualBpm", beat == 2 ? 130 : beat == 6 ? 124 : beat == 9 ? 130 : beat == 1 || beat == 3 ? 140 : 90);
                    demo.playSequence();
                    const auto opts = demo.midiOptions();
                    const int total = (int) (44100.0 * 60.0 / opts.bpm * 16.0 * 2.0);
                    juce::AudioBuffer<float> out(2, total);
                    juce::MidiBuffer none;
                    for (int pos = 0; pos + blockSize <= total; pos += blockSize) {
                        demo.processBlock(audio, none);
                        for (int c = 0; c < 2; ++c) out.copyFrom(c, pos, audio, c, 0, blockSize);
                    }
                    auto file = folder.getChildFile(juce::String("batida-") + juce::String(DrumMachine::patternName(beat)).replace(" ", "-").toLowerCase() + ".wav");
                    file.deleteFile();
                    juce::WavAudioFormat format;
                    std::unique_ptr<juce::AudioFormatWriter> writer(format.createWriterFor(file.createOutputStream().release(), 44100, 2, 16, {}, 0));
                    if (writer) writer->writeFromAudioSampleBuffer(out, 0, total);
                }
            }
        }
        {   // LINK: the loop goes to the channel file and reads back the same
            auto processorOwner = std::make_unique<ChordCodeProProcessor>(); auto& processor = *processorOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            processor.prepareToPlay(44100.0, 512);
            const auto file = AudioMakersLink::channelFile(4);
            file.deleteFile();
            processor.publishLinkNow();
            require(! file.existsAsFile(), "LINK wrote with the link off");
            choice(processor, "link", 4);
            processor.publishLinkNow();
            AudioMakersLink::LinkState state;
            require(AudioMakersLink::read(4, state), "LINK file missing or unreadable");
            const auto p = processor.getProgression();
            require(state.chords.size() == (size_t) p.chordCount, "LINK chord count");
            require(state.key == p.settings.key % 12 && state.scaleNotes.size() == 7, "LINK key or scale");
            require(state.loopBeats == ccp::loopBeats(p) && state.bars == p.bars, "LINK loop length");
            for (int i = 0; i < p.chordCount; ++i) {
                const auto& c = p.chords[(size_t) i];
                const auto& l = state.chords[(size_t) i];
                require(l.start == c.start && l.length == c.length && (int) l.notes.size() == c.noteCount, "LINK chord timing or notes");
                require(l.name == juce::String::fromUTF8(c.name.c_str()) && l.bass == l.notes.front(), "LINK chord name or bass");
            }
            const auto serial = state.serial;
            processor.setBars(8);
            processor.publishLinkNow();
            require(AudioMakersLink::read(4, state) && state.serial > serial && state.bars == 8, "LINK did not follow an edit");
            require(! file.getSiblingFile("canal-4.tmp").existsAsFile(), "LINK left its temp file");
            // the channel is kept with the session
            juce::MemoryBlock saved;
            processor.getStateInformation(saved);
            auto restoredOwner = std::make_unique<ChordCodeProProcessor>(); auto& restored = *restoredOwner;   // on the heap: the processor is big for the 1 MB Windows stack
            restored.setStateInformation(saved.getData(), (int) saved.getSize());
            require(restored.linkChannel() == 4, "LINK channel not saved with the session");
            AudioMakersLink::LinkState broken;
            require(! AudioMakersLink::fromJson("{\"format\":\"other\"}", broken), "LINK accepted another format");
            file.deleteFile();
            std::cout << "LINK: " << state.chords.size() << " chords, " << state.keyName << " " << state.scaleName << ", " << file.getParentDirectory().getFullPathName() << std::endl;
        }
        std::cout << "Audio transitions, release highlights, 4/8 chord MIDI and state tests passed\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n'; return 1;
    }
    return 0;
}
