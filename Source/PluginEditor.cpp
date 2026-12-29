#include "PluginEditor.h"
#include <BinaryData.h>
#include "ChordCodeTheme.h"
#include "Core/MidiFile.h"
#include "Core/Genres.h"
#include <cmath>

using namespace ChordCodeTheme;

namespace {
// The 100% window is 1200 px wide; the layout is drawn in design units (1600 x 990) and scaled.
constexpr float defaultWindowScale = 1200.0f / (float) designWidth;
constexpr float minWindowScale = 0.6f, maxWindowScale = 2.0f;
constexpr float panelScaleAt100 = 1200.0f / 960.0f;
constexpr const char* windowScaleKey = "windowScale";
juce::String utf(const char* text) { return juce::String::fromUTF8(text); }
const char* const noteNames[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

// panel geometry (design units)
const juce::Rectangle<int> editorPanel { 24, 84, 1176, 600 }, inspectorPanel { 1216, 84, 360, 600 },
                           knobPanel { 24, 700, 1176, 236 }, actionPanel { 1216, 700, 360, 236 }, helpArea { 24, 948, 1552, 30 };

constexpr juce::uint32 tonicColour = 0xffff7a12, subdominantColour = 0xffe6b26a, dominantColour = 0xffff5470;
constexpr juce::uint32 panelFill = 0xff0f1217, panelLine = 0xff1c2029, fieldFill = 0xff141820, fieldLine = 0xff232834, ink = 0xffd6dbe4;

juce::Colour functionColour(ccp::Function f) {
    return juce::Colour(f == ccp::Function::tonic ? tonicColour : f == ccp::Function::subdominant ? subdominantColour : dominantColour);
}

juce::String romanNumeral(const ccp::Chord& chord, int key) {
    static const char* numerals[] { "I", "II", "III", "IV", "V", "VI", "VII" };
    static const char* chromatic[] { "I", "bII", "II", "bIII", "III", "IV", "#IV", "V", "bVI", "VI", "bVII", "VII" };
    auto numeral = chord.quality >= 0 ? juce::String(chromatic[(size_t) (((chord.root - key) % 12 + 12) % 12)])
                                      : juce::String(numerals[(size_t) juce::jlimit(0, 6, chord.degree)]);
    auto suffix = utf(chord.name.c_str()).substring(1);
    if (suffix.startsWithChar('#') || suffix.startsWithChar('b')) suffix = suffix.substring(1);
    if (suffix.startsWith("dim") || suffix.startsWith("m7b5"))
        return numeral.toLowerCase() + utf("°");
    if (suffix.startsWithChar('m') && !suffix.startsWith("maj"))
        return numeral.toLowerCase();
    return numeral;
}

juce::String functionLabel(ccp::Function f) {
    return f == ccp::Function::tonic ? utf("Tônica") : f == ccp::Function::subdominant ? utf("Subdominante") : utf("Dominante");
}

void overline(juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour c = juce::Colour(textSecondary), float size = 12.0f) {
    g.setColour(c);
    g.setFont(labelFont(size));
    g.drawText(text, r, juce::Justification::centredLeft, false);
}

// ---- export helpers (from 1.4: accents in Windows paths, protected folders) -----------------
bool isPlainAscii(const juce::String& text) {
    for (auto c : text) if (c > 127) return false;
    return true;
}

bool writeMidiBytes(const juce::File& file, const std::vector<uint8_t>& bytes, juce::String& error) {
    const auto dir = file.getParentDirectory();
    if (const auto made = dir.createDirectory(); made.failed()) {
        error = made.getErrorMessage();
        return false;
    }
    if (!file.replaceWithData(bytes.data(), bytes.size())) {
        juce::FileOutputStream out(file);
        if (!out.openedOk()) {
            error = out.getStatus().failed() ? out.getStatus().getErrorMessage() : utf("sem permissão de escrita");
            return false;
        }
        out.setPosition(0);
        out.truncate();
        out.write(bytes.data(), bytes.size());
        out.flush();
        if (out.getStatus().failed()) { error = out.getStatus().getErrorMessage(); return false; }
    }
    if (!file.existsAsFile() || file.getSize() != (juce::int64) bytes.size()) {
        error = utf("o arquivo não ficou no disco (antivírus ou Acesso Controlado a Pastas?)");
        return false;
    }
    return true;
}

juce::Array<juce::File> dragFolders() {
    const auto sub = [](const juce::File& base) { return base.getChildFile("Audio Makers").getChildFile("Chord Code"); };
    juce::Array<juce::File> candidates;
    candidates.add(sub(juce::File::getSpecialLocation(juce::File::tempDirectory)));
   #if JUCE_WINDOWS
    if (const auto local = juce::SystemStats::getEnvironmentVariable("LOCALAPPDATA", {}); local.isNotEmpty())
        candidates.add(sub(juce::File(local)).getChildFile("MIDI"));
    if (const auto pub = juce::SystemStats::getEnvironmentVariable("PUBLIC", {}); pub.isNotEmpty())
        candidates.add(sub(juce::File(pub)).getChildFile("MIDI"));
    candidates.add(sub(juce::File::getSpecialLocation(juce::File::commonApplicationDataDirectory)).getChildFile("MIDI"));
   #endif
    candidates.add(sub(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)).getChildFile("MIDI"));
    candidates.add(sub(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)));
    candidates.add(sub(juce::File::getSpecialLocation(juce::File::userMusicDirectory)));
    juce::Array<juce::File> ascii, other;
    for (const auto& dir : candidates) {
        if (dir.getFullPathName().length() < 4 || ascii.contains(dir) || other.contains(dir)) continue;
        (isPlainAscii(dir.getFullPathName()) ? ascii : other).add(dir);
    }
    ascii.addArray(other);
    return ascii;
}

juce::String chordFileStem(const ccp::Progression& progression) {
    juce::StringArray names;
    for (int i = 0; i < progression.chordCount; ++i) {
        auto name = utf(progression.chords[(size_t) i].name.c_str());
        for (auto invalid : juce::String("/\\:*?\"<>| ")) name = name.replaceCharacter(invalid, '_');
        juce::String safe;
        for (auto c : name) safe << (c > 31 && c < 127 ? juce::String::charToString(c) : juce::String("_"));
        names.add(safe);
    }
    auto stem = names.joinIntoString("-").substring(0, 100).trimCharactersAtEnd("._ ");
    return stem.isEmpty() ? juce::String("Chord Code") : stem;
}

void fillField(juce::Graphics& g, juce::Rectangle<float> r, bool hover, float radius = 10.0f) {
    g.setColour(juce::Colour(hover ? 0xff181d26 : fieldFill));
    g.fillRoundedRectangle(r, radius);
    g.setColour(juce::Colour(hover ? 0xff2c3240 : fieldLine));
    g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
}
}

namespace ccui {

// ---- FlatButton -----------------------------------------------------------------------------
void FlatButton::paintButton(juce::Graphics& g, bool over, bool down) {
    auto r = getLocalBounds().toFloat();
    const bool enabled = isEnabled();
    if (style == Style::round) {
        const auto c = r.reduced(6.0f);
        g.setColour(juce::Colours::white.withAlpha(over ? 0.10f : 0.06f));
        g.fillEllipse(r);
        g.setColour(juce::Colour(on ? 0xffffffff : 0xffeef1f6).withMultipliedBrightness(down ? 0.9f : 1.0f));
        g.fillEllipse(c);
        AMUI::drawIcon(g, on ? AMUI::Icon::stop : AMUI::Icon::play, c.withSizeKeepingCentre(22.0f, 22.0f), juce::Colour(background));
        return;
    }
    if (style == Style::hero) {
        g.setGradientFill(accentGradient(r));
        g.fillRoundedRectangle(r, 12.0f);
        if (over) { g.setColour(juce::Colours::white.withAlpha(0.08f)); g.fillRoundedRectangle(r, 12.0f); }
        if (down) { g.setColour(juce::Colours::black.withAlpha(0.10f)); g.fillRoundedRectangle(r, 12.0f); }
        const auto text = getButtonText();
        const auto f = buttonFont(22.0f).withExtraKerningFactor(AMUI::kerningHero);
        const float w = (float) juce::GlyphArrangement::getStringWidthInt(f, text) + 30.0f;
        auto content = r.withSizeKeepingCentre(w, 30.0f);
        AMUI::drawIcon(g, icon, content.removeFromLeft(22.0f).withSizeKeepingCentre(20.0f, 20.0f), juce::Colour(0xfffff4ea));
        g.setColour(juce::Colour(0xfffff4ea));
        g.setFont(f);
        g.drawText(text, content.withTrimmedLeft(8.0f), juce::Justification::centredLeft, false);
        return;
    }
    const auto accent = juce::Colour(orangeBrand);
    g.setColour(juce::Colour(on ? 0xff22170f : (over ? 0xff181d26 : fieldFill)));
    g.fillRoundedRectangle(r.reduced(0.5f), 10.0f);
    g.setColour(on ? accent.withAlpha(0.8f) : juce::Colour(over ? 0xff2c3240 : fieldLine));
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
    const auto colour = (on ? accent : juce::Colour(ink)).withAlpha(enabled ? 1.0f : 0.4f);
    if (style == Style::icon || getButtonText().isEmpty()) {
        AMUI::drawIcon(g, icon, r.withSizeKeepingCentre(18.0f, 18.0f), colour);
        return;
    }
    const auto f = buttonFont(15.0f);
    const auto text = getButtonText();
    const float w = (float) juce::GlyphArrangement::getStringWidthInt(f, text) + 28.0f;
    auto content = r.withSizeKeepingCentre(w, 20.0f);
    AMUI::drawIcon(g, icon, content.removeFromLeft(18.0f), colour);
    g.setColour(colour);
    g.setFont(f);
    g.drawText(text, content.withTrimmedLeft(10.0f), juce::Justification::centredLeft, false);
}

// ---- ChoiceChip -----------------------------------------------------------------------------
juce::Rectangle<float> ChoiceChip::lockArea() const { return { (float) getWidth() - 34.0f, 0.0f, 30.0f, (float) getHeight() }; }

void ChoiceChip::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    const bool hover = isMouseOver();
    fillField(g, r, hover);
    if (locked) { g.setColour(juce::Colour(orangeBrand).withAlpha(0.45f)); g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f); }
    overline(g, label, { 14.0f, 5.0f, r.getWidth() - 50.0f, 14.0f }, juce::Colour(textQuiet), 10.5f);
    g.setColour(juce::Colour(textPrimary));
    g.setFont(semi(15.0f));
    g.drawFittedText(value, juce::Rectangle<int>(14, 18, getWidth() - 52, 18), juce::Justification::centredLeft, 1, 0.9f);
    const auto icon = lockArea().withSizeKeepingCentre(14.0f, 14.0f);
    if (lockable && (locked || hover))
        AMUI::drawIcon(g, locked ? AMUI::Icon::lock : AMUI::Icon::unlock, icon, locked ? juce::Colour(orangeBrand) : juce::Colour(textQuiet));
    else
        AMUI::drawIcon(g, AMUI::Icon::chevron, icon, juce::Colour(textQuiet));
}

void ChoiceChip::mouseUp(const juce::MouseEvent& e) {
    if (!getLocalBounds().contains(e.getPosition())) return;
    if (lockable && lockArea().contains(e.position)) { if (onLock) onLock(); return; }
    if (onOpen) onOpen();
}

// ---- Pill -----------------------------------------------------------------------------------
void Pill::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    const bool hover = isMouseOver();
    g.setColour(juce::Colour(on ? 0xff1d140d : (hover ? 0xff151920 : 0x00000000)));
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(on ? juce::Colour(orangeBrand).withAlpha(0.55f) : juce::Colour(hover ? 0xff2c3240 : 0xff1f242e));
    g.drawRoundedRectangle(r, 10.0f, 1.0f);
    auto content = r.reduced(14.0f, 0.0f);
    if (dot) {
        const auto d = content.removeFromLeft(8.0f).withSizeKeepingCentre(8.0f, 8.0f);
        const auto c = live ? juce::Colour(0xff3ddc84) : juce::Colour(textQuiet);
        if (live) { g.setColour(c.withAlpha(0.25f)); g.fillEllipse(d.expanded(4.0f)); }
        g.setColour(c);
        g.fillEllipse(d);
        content.removeFromLeft(8.0f);
    } else {
        AMUI::drawIcon(g, AMUI::Icon::right, content.removeFromLeft(16.0f).withSizeKeepingCentre(15.0f, 15.0f), on ? juce::Colour(orangeBrand) : juce::Colour(textQuiet));
        content.removeFromLeft(8.0f);
    }
    g.setColour(on || dot ? juce::Colour(ink) : juce::Colour(textSecondary));
    g.setFont(semi(13.0f));
    g.drawText(text, content, juce::Justification::centredLeft, false);
}

// ---- Segmented ------------------------------------------------------------------------------
void Segmented::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0d1015));
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(juce::Colour(fieldLine));
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
    if (items.isEmpty()) return;
    const float w = (r.getWidth() - 8.0f) / (float) items.size();
    for (int i = 0; i < items.size(); ++i) {
        const auto cell = juce::Rectangle<float>(4.0f + w * (float) i, 4.0f, w, r.getHeight() - 8.0f);
        if (i == selected) { g.setColour(juce::Colour(0xff222834)); g.fillRoundedRectangle(cell.reduced(1.0f, 0.0f), 7.0f); }
        else if (i == hovered) { g.setColour(juce::Colour(0xff161a22)); g.fillRoundedRectangle(cell.reduced(1.0f, 0.0f), 7.0f); }
        g.setColour(i == selected ? juce::Colour(textPrimary) : juce::Colour(textSecondary));
        g.setFont(semi(14.0f));
        g.drawFittedText(items[i], cell.toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
}

void Segmented::mouseMove(const juce::MouseEvent& e) {
    const int h = items.isEmpty() ? -1 : juce::jlimit(0, items.size() - 1, (int) ((e.position.x - 4.0f) / ((getWidth() - 8.0f) / (float) items.size())));
    if (h != hovered) { hovered = h; repaint(); }
    if (h >= 0 && h < (int) itemHelp.size()) setTooltip(itemHelp[(size_t) h]);
}

void Segmented::mouseUp(const juce::MouseEvent& e) {
    if (items.isEmpty() || !getLocalBounds().contains(e.getPosition())) return;
    const int i = juce::jlimit(0, items.size() - 1, (int) ((e.position.x - 4.0f) / ((getWidth() - 8.0f) / (float) items.size())));
    if (onSelect) onSelect(i);
}

// ---- SteppedKnob ----------------------------------------------------------------------------
juce::String SteppedKnob::helpText() const {
    auto t = const_cast<SteppedKnob*>(this)->getTooltip();
    if (value >= 0 && value < (int) levelHelp.size()) t << "  Agora: " << levels[value] << ", " << levelHelp[(size_t) value];
    return t;
}

void SteppedKnob::paint(juce::Graphics& g) {
    const auto c = centre();
    const int n = juce::jmax(1, levels.size());
    const float r = 50.0f, start = -juce::MathConstants<float>::pi * 0.75f, span = juce::MathConstants<float>::pi * 1.5f;
    const float gap = juce::degreesToRadians(n > 4 ? 10.0f : 12.0f), seg = span / (float) n;
    const auto accent = juce::Colour(orangeBrand);
    for (int i = 0; i < n; ++i) {
        juce::Path arc;
        const float a0 = start + seg * (float) i + gap * 0.5f, a1 = start + seg * (float) (i + 1) - gap * 0.5f;
        arc.addCentredArc(c.x, c.y, r, r, 0.0f, a0, a1, true);
        g.setColour(i <= value ? accent : juce::Colour(0xff232833));
        g.strokePath(arc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        const float mid = (a0 + a1) * 0.5f;
        const auto dot = c.getPointOnCircumference(r + 13.0f, mid);
        g.setColour(i == value ? accent : juce::Colour(0xff3a404c));
        g.fillEllipse(juce::Rectangle<float>(4.5f, 4.5f).withCentre(dot));
    }
    const auto body = juce::Rectangle<float>(68.0f, 68.0f).withCentre(c);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff222731), body.getX(), body.getY(), juce::Colour(0xff0e1116), body.getX(), body.getBottom(), false));
    g.fillEllipse(body);
    g.setColour(juce::Colour(isMouseOver() ? 0xff3a4150 : 0xff272c37));
    g.drawEllipse(body, 1.0f);
    const float pointer = start + seg * ((float) value + 0.5f);
    g.setColour(juce::Colours::white);
    g.drawLine(juce::Line<float>(c.getPointOnCircumference(14.0f, pointer), c.getPointOnCircumference(26.0f, pointer)), 3.5f);

    g.setFont(labelFont(10.5f));
    g.setColour(juce::Colour(textQuiet));
    g.drawText(minLabel, juce::Rectangle<float>(c.x - 100.0f, 138.0f, 90.0f, 14.0f), juce::Justification::centredRight, false);
    g.drawText(maxLabel, juce::Rectangle<float>(c.x + 10.0f, 138.0f, 90.0f, 14.0f), juce::Justification::centredLeft, false);
    g.setFont(labelFont(13.0f));
    g.setColour(juce::Colour(ink));
    g.drawText(title, juce::Rectangle<float>(0.0f, 160.0f, (float) getWidth(), 18.0f), juce::Justification::centred, false);
    g.setFont(semi(16.0f));
    g.setColour(accent);
    g.drawText(levels[juce::jlimit(0, n - 1, value)], juce::Rectangle<float>(0.0f, 180.0f, (float) getWidth(), 22.0f), juce::Justification::centred, false);
}

void SteppedKnob::set(int v) {
    v = juce::jlimit(0, juce::jmax(0, levels.size() - 1), v);
    if (v == value) return;
    value = v;
    repaint();
    if (onChange) onChange(value);
}

void SteppedKnob::mouseDown(const juce::MouseEvent&) { dragStartValue = value; dragged = false; }

void SteppedKnob::mouseDrag(const juce::MouseEvent& e) {
    const int steps = (int) std::round((float) -e.getDistanceFromDragStartY() / 26.0f + (float) e.getDistanceFromDragStartX() / 40.0f);
    if (std::abs(e.getDistanceFromDragStartY()) > 4 || std::abs(e.getDistanceFromDragStartX()) > 4) dragged = true;
    if (dragged) set(dragStartValue + steps);
}

void SteppedKnob::mouseUp(const juce::MouseEvent& e) {
    if (dragged) return;
    // a click on the arc picks that level; a click on the knob moves one step
    const auto c = centre();
    const float d = e.position.getDistanceFrom(c);
    const int n = juce::jmax(1, levels.size());
    if (d > 36.0f && d < 72.0f) {
        float a = std::atan2(e.position.x - c.x, c.y - e.position.y);   // 0 at the top, clockwise
        const float start = -juce::MathConstants<float>::pi * 0.75f, span = juce::MathConstants<float>::pi * 1.5f;
        set(juce::jlimit(0, n - 1, (int) std::floor((a - start) / span * (float) n)));
    } else if (d <= 36.0f) {
        set(value + 1 >= n ? 0 : value + 1);
    }
}

void SteppedKnob::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w) {
    const float delta = std::abs(w.deltaY) > std::abs(w.deltaX) ? w.deltaY : w.deltaX;
    if (std::abs(delta) > 0.0f) set(value + (delta > 0 ? 1 : -1));
}

// ---- DragTile -------------------------------------------------------------------------------
void DragTile::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat().reduced(1.0f);
    const bool hover = isMouseOver();
    g.setColour(juce::Colour(hover ? 0xff161a22 : 0xff0f1217));
    g.fillRoundedRectangle(r, 10.0f);
    juce::Path outline;
    outline.addRoundedRectangle(r, 10.0f);
    juce::Path dashed;
    const float dashes[] { 5.0f, 4.0f };
    juce::PathStrokeType(1.0f).createDashedStroke(dashed, outline, dashes, 2);
    g.setColour(juce::Colour(hover ? 0xff4a5262 : 0xff2a303c));
    g.fillPath(dashed);
    const auto f = buttonFont(15.0f);
    const float w = (float) juce::GlyphArrangement::getStringWidthInt(f, text) + 26.0f;
    auto content = r.withSizeKeepingCentre(w, 18.0f);
    // grip dots
    auto grip = content.removeFromLeft(10.0f);
    g.setColour(juce::Colour(textSecondary));
    for (int y = 0; y < 3; ++y) for (int x = 0; x < 2; ++x)
        g.fillEllipse(grip.getX() + 1.0f + 5.0f * (float) x, grip.getY() + 3.0f + 5.0f * (float) y, 2.4f, 2.4f);
    g.setColour(juce::Colour(ink));
    g.setFont(f);
    g.drawText(text, content.withTrimmedLeft(10.0f), juce::Justification::centredLeft, false);
}

// ---- RollView -------------------------------------------------------------------------------
void RollView::fitRange() {
    int lo = 127, hi = 0;
    for (int i = 0; i < progression.chordCount; ++i)
        for (int n = 0; n < progression.chords[(size_t) i].noteCount; ++n) { lo = juce::jmin(lo, progression.chords[(size_t) i].notes[(size_t) n]); hi = juce::jmax(hi, progression.chords[(size_t) i].notes[(size_t) n]); }
    if (lo > hi) { lo = 48; hi = 72; }
    lo = juce::jmax(12, lo - 4); hi = juce::jmin(115, hi + 4);
    while (hi - lo < 36) { if (hi < 115) ++hi; if (hi - lo < 36 && lo > 12) --lo; }
    lowNote = lo; highNote = hi;
}
float RollView::xOf(double beat) const {
    const float w = (float) getWidth() - (float) keysWidth;
    return (float) keysWidth + (float) (beat / juce::jmax(1.0, ccp::loopBeats(progression))) * w;
}
double RollView::beatAt(float x) const {
    const float w = (float) getWidth() - (float) keysWidth;
    return (double) ((x - (float) keysWidth) / w) * ccp::loopBeats(progression);
}
float RollView::yOf(int note) const {
    const float rowH = ((float) getHeight() - (float) rollTop) / (float) (highNote - lowNote + 1);
    return (float) rollTop + (float) (highNote - note) * rowH;
}
int RollView::noteAt(float y) const {
    const float rowH = ((float) getHeight() - (float) rollTop) / (float) (highNote - lowNote + 1);
    return juce::jlimit(lowNote, highNote, highNote - (int) std::floor((y - (float) rollTop) / rowH));
}
juce::Rectangle<float> RollView::blockBounds(int i) const {
    const auto& c = progression.chords[(size_t) i];
    const float x0 = xOf(c.start), x1 = xOf(c.start + c.length);
    return { x0 + 2.0f, (float) laneTop + 2.0f, juce::jmax(6.0f, x1 - x0 - 4.0f), (float) laneHeight - 4.0f };
}
juce::Rectangle<float> RollView::regenArea(int i) const { const auto b = blockBounds(i); return { b.getRight() - 64.0f, b.getY() + 10.0f, 26.0f, 26.0f }; }
juce::Rectangle<float> RollView::lockArea(int i) const { const auto b = blockBounds(i); return { b.getRight() - 34.0f, b.getY() + 10.0f, 26.0f, 26.0f }; }

int RollView::blockAt(juce::Point<float> p) const {
    for (int i = 0; i < progression.chordCount; ++i) if (blockBounds(i).expanded(2.0f, 0.0f).contains(p)) return i;
    return -1;
}
int RollView::boundaryAt(juce::Point<float> p) const {
    if (p.y < (float) laneTop || p.y > (float) (laneTop + laneHeight)) return -1;
    for (int i = 0; i + 1 < progression.chordCount; ++i)
        if (std::abs(p.x - xOf(progression.chords[(size_t) (i + 1)].start)) < 6.0f) return i;
    return -1;
}
int RollView::chordAtBeat(double beat) const {
    int found = -1;
    for (int i = 0; i < progression.chordCount; ++i) if (progression.chords[(size_t) i].start <= beat + 1.0e-9) found = i;
    return found;
}
bool RollView::noteHit(juce::Point<float> p, int& chord, int& noteIndex) const {
    if (p.y < (float) rollTop || p.x < (float) keysWidth) return false;
    chord = chordAtBeat(beatAt(p.x));
    if (chord < 0) return false;
    const int pitch = noteAt(p.y);
    const auto& c = progression.chords[(size_t) chord];
    for (int i = 0; i < c.noteCount; ++i) if (c.notes[(size_t) i] == pitch) { noteIndex = i; return true; }
    return false;
}

void RollView::paint(juce::Graphics& g) {
    const float W = (float) getWidth(), H = (float) getHeight();
    const double L = ccp::loopBeats(progression);
    const float rowH = (H - (float) rollTop) / (float) (highNote - lowNote + 1);
    auto isBlack = [](int n) { const int k = n % 12; return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; };

    // roll background rows
    for (int n = lowNote; n <= highNote; ++n) {
        const float y = yOf(n);
        g.setColour(juce::Colour(isBlack(n) ? 0xff0c0f14 : 0xff11141b));
        g.fillRect((float) keysWidth, y, W - (float) keysWidth, rowH);
        if (n % 12 == 0) { g.setColour(juce::Colour(0xff20242d)); g.fillRect((float) keysWidth, y + rowH - 1.0f, W - (float) keysWidth, 1.0f); }
    }
    // keyboard
    g.setColour(juce::Colour(0xffc9cdd6));
    g.fillRoundedRectangle(0.0f, (float) rollTop, (float) keysWidth - 6.0f, H - (float) rollTop, 3.0f);
    for (int n = lowNote; n <= highNote; ++n) {
        const float y = yOf(n);
        if (isBlack(n)) { g.setColour(juce::Colour(0xff1a1d24)); g.fillRoundedRectangle(0.0f, y + 1.0f, 28.0f, rowH - 2.0f, 2.0f); }
        if (n % 12 == 0 || n % 12 == 5) { g.setColour(juce::Colour(0xff8d929c)); g.fillRect(0.0f, y + rowH - 1.0f, (float) keysWidth - 6.0f, 1.0f); }
        if (n % 12 == 0) {
            g.setColour(juce::Colour(0xff4a505c));
            g.setFont(semi(9.5f));
            g.drawText("C" + juce::String(n / 12 - 1), juce::Rectangle<float>(28.0f, y, (float) keysWidth - 36.0f, rowH), juce::Justification::centredRight, false);
        }
    }
    // beat and bar lines, ruler
    for (int b = 0; b <= (int) L; ++b) {
        const float x = xOf(b);
        const bool bar = b % 4 == 0;
        g.setColour(juce::Colours::white.withAlpha(bar ? 0.08f : 0.03f));
        g.fillRect(x, (float) rollTop, 1.0f, H - (float) rollTop);
        g.setColour(juce::Colour(bar ? 0xff2e3440 : 0xff262b36));
        g.fillRect(x, bar ? 0.0f : 14.0f, 1.0f, bar ? (float) rulerHeight : 10.0f);
        if (bar && b < (int) L) {
            g.setColour(juce::Colour(textSecondary));
            g.setFont(semi(12.0f));
            g.drawText(juce::String(b / 4 + 1), juce::Rectangle<float>(x + 6.0f, 0.0f, 40.0f, 16.0f), juce::Justification::centredLeft, false);
        }
    }
    // notes (what each chord holds; the groove shapes how they are played)
    for (int i = 0; i < progression.chordCount; ++i) {
        const auto& c = progression.chords[(size_t) i];
        const auto colour = functionColour(c.function);
        const bool sel = i == selected;
        const float x0 = xOf(c.start) + 2.0f, x1 = xOf(c.start + c.length) - 3.0f;
        for (int n = 0; n < c.noteCount; ++n) {
            int pitch = c.notes[(size_t) n];
            if (drag == Drag::note && i == dragChord && n == dragNote) pitch = dragPitch;
            if (pitch < lowNote || pitch > highNote) continue;
            const auto bar = juce::Rectangle<float>(x0, yOf(pitch) + 1.0f, juce::jmax(3.0f, x1 - x0), juce::jmax(3.0f, rowH - 2.0f));
            if (sel) { g.setColour(colour.withAlpha(0.25f)); g.fillRoundedRectangle(bar.expanded(2.0f, 2.0f), 4.0f); }
            g.setColour(colour.withAlpha(sel ? 1.0f : 0.68f));
            g.fillRoundedRectangle(bar, 3.0f);
        }
    }
    // chord lane
    for (int i = 0; i < progression.chordCount; ++i) {
        const auto& c = progression.chords[(size_t) i];
        const auto b = blockBounds(i);
        const auto colour = functionColour(c.function);
        const bool sel = i == selected, hover = b.contains(hoverPoint);
        g.setColour(sel ? colour.withAlpha(0.16f).overlaidWith(juce::Colour(0x00000000)) : juce::Colour(hover ? 0xff191e27 : 0xff151922));
        if (sel) { g.setColour(juce::Colour(0xff151922)); g.fillRoundedRectangle(b, 10.0f); g.setColour(colour.withAlpha(0.16f)); }
        g.fillRoundedRectangle(b, 10.0f);
        g.setColour(sel ? colour : juce::Colour(i == armed ? 0xffff3b3b : 0xff232834));
        g.drawRoundedRectangle(b.reduced(0.5f), 10.0f, sel ? 1.5f : 1.0f);
        {
            juce::Graphics::ScopedSaveState save(g);
            juce::Path clip; clip.addRoundedRectangle(b, 10.0f);
            g.reduceClipRegion(clip);
            g.setColour(colour);
            g.fillRect(b.getX(), b.getY(), 3.0f, b.getHeight());
        }
        auto text = b.reduced(10.0f, 6.0f).withTrimmedLeft(2.0f);
        const bool showIcons = sel && b.getWidth() > 110.0f;
        if (showIcons) text = text.withTrimmedRight(62.0f);
        const float nameSize = b.getWidth() < 64.0f ? 14.0f : 18.0f;
        g.setColour(juce::Colour(textPrimary).withAlpha(c.transition && !sel ? 0.82f : 1.0f));
        g.setFont(semi(nameSize));
        g.drawFittedText(utf(c.name.c_str()), text.removeFromTop(24.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour(colour);
        g.setFont(semi(12.0f));
        g.drawText(romanNumeral(c, progression.settings.key), text.removeFromTop(16.0f), juce::Justification::centredLeft, false);
        if (showIcons) {
            for (auto area : { regenArea(i), lockArea(i) }) { g.setColour(colour.withAlpha(0.22f)); g.fillRoundedRectangle(area, 7.0f); }
            AMUI::drawIcon(g, AMUI::Icon::variation, regenArea(i).withSizeKeepingCentre(14.0f, 14.0f), colour);
            AMUI::drawIcon(g, locked[(size_t) i] ? AMUI::Icon::lock : AMUI::Icon::unlock, lockArea(i).withSizeKeepingCentre(14.0f, 14.0f), colour);
        } else if (locked[(size_t) i]) {
            AMUI::drawIcon(g, AMUI::Icon::lock, juce::Rectangle<float>(b.getRight() - 20.0f, b.getY() + 8.0f, 12.0f, 12.0f), colour);
        }
        if (i == armed) AMUI::drawIcon(g, AMUI::Icon::record, juce::Rectangle<float>(b.getRight() - 20.0f, b.getBottom() - 20.0f, 12.0f, 12.0f), juce::Colour(0xffff3b3b));
    }
    // boundary under the mouse
    if (const int bi = boundaryAt(hoverPoint); bi >= 0 || drag == Drag::boundary) {
        const int k = drag == Drag::boundary ? dragChord : bi;
        if (k >= 0 && k + 1 < progression.chordCount) {
            const float x = xOf(progression.chords[(size_t) (k + 1)].start);
            g.setColour(juce::Colour(orangeBrand));
            g.fillRoundedRectangle(x - 1.5f, (float) laneTop + 8.0f, 3.0f, (float) laneHeight - 16.0f, 1.5f);
        }
    }
    // playhead
    if (playhead >= 0.0) {
        const float x = xOf(playhead);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.fillRect(x - 1.0f, 8.0f, 2.0f, H - 8.0f);
        juce::Path tri; tri.addTriangle(x - 7.0f, 0.0f, x + 7.0f, 0.0f, x, 9.0f);
        g.fillPath(tri);
    }
}

void RollView::mouseMove(const juce::MouseEvent& e) {
    hoverPoint = e.position;
    setMouseCursor(boundaryAt(e.position) >= 0 ? juce::MouseCursor::LeftRightResizeCursor
                   : [&] { int c, n; return noteHit(e.position, c, n); }() ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
    repaint();
}

void RollView::mouseDown(const juce::MouseEvent& e) {
    drag = Drag::none;
    if (e.mods.isPopupMenu()) {
        int i = blockAt(e.position);
        if (i < 0 && e.position.y >= (float) rollTop) i = chordAtBeat(beatAt(e.position.x));
        if (i >= 0 && onMenu) onMenu(i);
        return;
    }
    if (const int bi = boundaryAt(e.position); bi >= 0) { drag = Drag::boundary; dragChord = bi; return; }
    if (const int i = blockAt(e.position); i >= 0) {
        if (i == selected && blockBounds(i).getWidth() > 110.0f) {
            if (regenArea(i).contains(e.position)) { if (onRegenerate) onRegenerate(i); return; }
            if (lockArea(i).contains(e.position)) { if (onLock) onLock(i); return; }
        }
        if (onSelect) onSelect(i);
        return;
    }
    int c = -1, n = -1;
    if (noteHit(e.position, c, n)) {
        drag = Drag::note; dragChord = c; dragNote = n;
        dragPitch = dragOriginalPitch = progression.chords[(size_t) c].notes[(size_t) n];
        if (c != selected && onSelect) onSelect(c);
        return;
    }
    if (e.position.y >= (float) rollTop) { const int at = chordAtBeat(beatAt(e.position.x)); if (at >= 0 && onSelect) onSelect(at); }
}

void RollView::mouseDrag(const juce::MouseEvent& e) {
    if (drag == Drag::boundary) {
        const double beat = std::round(beatAt(e.position.x) * 2.0) / 2.0;
        if (onMoveBoundary) onMoveBoundary(dragChord, beat);
    } else if (drag == Drag::note) {
        const int p = noteAt(e.position.y);
        if (p != dragPitch) { dragPitch = p; repaint(); }
    }
}

void RollView::mouseUp(const juce::MouseEvent&) {
    if (drag == Drag::note && dragPitch != dragOriginalPitch && dragChord >= 0 && dragChord < progression.chordCount) {
        const auto& c = progression.chords[(size_t) dragChord];
        std::vector<int> notes;
        for (int i = 0; i < c.noteCount; ++i) notes.push_back(i == dragNote ? dragPitch : c.notes[(size_t) i]);
        const int chord = dragChord;
        drag = Drag::none;
        if (onSetNotes) onSetNotes(chord, notes);
    }
    drag = Drag::none;
    repaint();
}

void RollView::mouseDoubleClick(const juce::MouseEvent& e) {
    if (e.position.y < (float) rollTop) return;
    int c = -1, n = -1;
    if (noteHit(e.position, c, n)) {
        const auto& chord = progression.chords[(size_t) c];
        if (chord.noteCount <= 1) return;
        std::vector<int> notes;
        for (int i = 0; i < chord.noteCount; ++i) if (i != n) notes.push_back(chord.notes[(size_t) i]);
        if (onSetNotes) onSetNotes(c, notes);
        return;
    }
    c = chordAtBeat(beatAt(e.position.x));
    if (c < 0) return;
    const auto& chord = progression.chords[(size_t) c];
    if (chord.noteCount >= ccp::maxNotes) return;
    std::vector<int> notes(chord.notes.begin(), chord.notes.begin() + chord.noteCount);
    notes.push_back(noteAt(e.position.y));
    if (onSetNotes) onSetNotes(c, notes);
}

juce::String RollView::getTooltip() {
    const auto p = hoverPoint;
    if (p.x < 0) return {};
    if (boundaryAt(p) >= 0) return utf("Arraste a divisa para mudar onde um acorde termina e o próximo começa (de meio em meio tempo).");
    if (const int i = blockAt(p); i >= 0) {
        if (i == selected && blockBounds(i).getWidth() > 110.0f) {
            if (regenArea(i).contains(p)) return utf("Troca só este acorde por outro que caiba no mesmo lugar.");
            if (lockArea(i).contains(p)) return utf("Trava este acorde: GERAR e VARIAÇÃO mantêm ele e o lugar dele no loop.");
        }
        return utf("Clique para ouvir e editar este acorde no painel da direita. Botão direito: dividir, remover, gravar do teclado MIDI.");
    }
    if (p.y < (float) laneTop) return utf("Régua do loop: os números são os compassos. A linha branca mostra onde o play está.");
    if (p.x < (float) keysWidth) return utf("Teclado do piano roll: cada linha é uma nota.");
    int c, n;
    if (noteHit(p, c, n)) return utf("Arraste a nota para cima ou para baixo para trocar a altura. Duplo clique apaga a nota.");
    return utf("Piano roll: as notas de cada acorde. Duplo clique num espaço vazio adiciona uma nota ao acorde daquele trecho.");
}

// ---- OverviewTrack --------------------------------------------------------------------------
void OverviewTrack::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b0d12));
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(juce::Colour(0xff1f242e));
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
    const double L = juce::jmax(1.0, ccp::loopBeats(progression));
    const float w = r.getWidth() - 8.0f;
    for (int i = 0; i < progression.chordCount; ++i) {
        const auto& c = progression.chords[(size_t) i];
        const float x0 = 4.0f + (float) (c.start / L) * w, x1 = 4.0f + (float) ((c.start + c.length) / L) * w;
        const bool past = playhead >= 0.0 && c.start + c.length <= playhead;
        const bool now = playhead >= 0.0 && c.start <= playhead && playhead < c.start + c.length;
        g.setColour(functionColour(c.function).withAlpha(now ? 0.9f : (past ? 0.5f : (i == selected ? 0.45f : 0.22f))));
        g.fillRoundedRectangle(x0 + 1.5f, 6.0f, juce::jmax(2.0f, x1 - x0 - 3.0f), r.getHeight() - 12.0f, 6.0f);
    }
    for (int b = 4; b < (int) L; b += 4) {
        g.setColour(juce::Colour(0xff2a2f3a));
        g.fillRect(4.0f + (float) (b / L) * w, 0.0f, 1.0f, r.getHeight());
    }
    if (playhead >= 0.0) {
        const float x = 4.0f + (float) (playhead / L) * w;
        g.setColour(juce::Colours::white);
        g.fillRect(x - 1.0f, 0.0f, 2.0f, r.getHeight());
        g.fillEllipse(juce::Rectangle<float>(14.0f, 14.0f).withCentre({ x, r.getCentreY() }));
    }
}

void OverviewTrack::mouseUp(const juce::MouseEvent& e) {
    const double L = juce::jmax(1.0, ccp::loopBeats(progression));
    const double beat = (double) ((e.position.x - 4.0f) / ((float) getWidth() - 8.0f)) * L;
    int found = -1;
    for (int i = 0; i < progression.chordCount; ++i) if (progression.chords[(size_t) i].start <= beat) found = i;
    if (found >= 0 && onSelect) onSelect(found);
}

// ---- HelpStrip ------------------------------------------------------------------------------
void HelpStrip::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0d1015));
    g.fillRoundedRectangle(r, 9.0f);
    g.setColour(juce::Colour(0xff1a1e26));
    g.drawRoundedRectangle(r.reduced(0.5f), 9.0f, 1.0f);
    auto badge = juce::Rectangle<float>(10.0f, r.getCentreY() - 9.0f, 18.0f, 18.0f);
    g.setColour(juce::Colour(orangeBrand).withAlpha(0.18f));
    g.fillEllipse(badge);
    g.setColour(juce::Colour(orangeBrand));
    g.setFont(semi(12.5f));
    g.drawText("?", badge, juce::Justification::centred, false);
    g.setColour(juce::Colour(textSecondary));
    g.setFont(font(14.0f));
    g.drawFittedText(text, r.withTrimmedLeft(38.0f).withTrimmedRight(12.0f).toNearestInt(), juce::Justification::centredLeft, 1, 0.85f);
}

// ---- AlternativeRow / StepField -------------------------------------------------------------
void AlternativeRow::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    fillField(g, r, isMouseOver());
    g.setColour(juce::Colour(textPrimary));
    g.setFont(semi(15.5f));
    g.drawText(name, r.withTrimmedLeft(16.0f), juce::Justification::centredLeft, false);
    g.setColour(juce::Colour(textQuiet));
    g.setFont(font(13.0f));
    g.drawText(reason, r.withTrimmedRight(16.0f), juce::Justification::centredRight, false);
}

void StepField::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    overline(g, label, { 0.0f, 0.0f, r.getWidth(), 16.0f }, juce::Colour(textQuiet), 11.0f);
    g.setColour(juce::Colour(textPrimary));
    g.setFont(semi(15.5f));
    g.drawFittedText(value, juce::Rectangle<int>(0, 20, getWidth() - 50, 24), juce::Justification::centredLeft, 1, 0.8f);
    AMUI::drawIcon(g, AMUI::Icon::left, { r.getRight() - 46.0f, 24.0f, 16.0f, 16.0f }, juce::Colour(textSecondary));
    AMUI::drawIcon(g, AMUI::Icon::right, { r.getRight() - 20.0f, 24.0f, 16.0f, 16.0f }, juce::Colour(textSecondary));
}

void StepField::mouseUp(const juce::MouseEvent& e) {
    if (!getLocalBounds().contains(e.getPosition())) return;
    if (e.position.x > (float) getWidth() - 26.0f) { if (onStep) onStep(1); }
    else if (e.position.x > (float) getWidth() - 52.0f) { if (onStep) onStep(-1); }
    else if (onOpen) onOpen();
}
}

// ============================================================================================

ChordCodeProEditor::ChordCodeProEditor(ChordCodeProProcessor& p) : AudioProcessorEditor(&p), pro(p) {
    setLookAndFeel(&laf);
    setOpaque(true);
    addAndMakeVisible(content);
    content.setInterceptsMouseClicks(false, true);
    constrainer.setFixedAspectRatio((double) designWidth / (double) designHeight);
    constrainer.setSizeLimits(juce::roundToInt(designWidth * defaultWindowScale * minWindowScale),
                              juce::roundToInt(designHeight * defaultWindowScale * minWindowScale),
                              juce::roundToInt(designWidth * defaultWindowScale * maxWindowScale),
                              juce::roundToInt(designHeight * defaultWindowScale * maxWindowScale));
    setConstrainer(&constrainer);
    setResizable(true, true);
    applyWindowScale((float) license->getPreference(windowScaleKey, 1.0));

    // ---- header
    keyChip.label = "TOM"; scaleChip.label = "ESCALA"; styleChip.label = "ESTILO"; moodChip.label = "VIBE";
    const std::array<ccui::ChoiceChip*, 4> chips { &keyChip, &scaleChip, &styleChip, &moodChip };
    const char* chipParams[] { "key", "scale", "style", "mood" };
    for (int i = 0; i < 4; ++i) {
        auto* chip = chips[(size_t) i];
        chip->lockable = true;
        chip->setMouseCursor(juce::MouseCursor::PointingHandCursor);
        content.addAndMakeVisible(*chip);
        const char* id = chipParams[i];
        chip->onOpen = [this, chip, id, i] {
            showChoiceMenu(id, *chip, [this, i] {
                if (i == 0) pro.setKey(param("key")); else if (i >= 2) pro.rebuildForSettings();   // the scale waits for GERAR
                refresh();
            });
        };
        chip->onLock = [this, i] { pro.toggleOptionLock(i); refresh(); };
    }
    keyChip.setTooltip(utf("TOM: a nota que soa como \"casa\". Trocar o tom transpõe os mesmos acordes. Automático sorteia um tom a cada GERAR. O cadeado trava o tom no ALEATÓRIO."));
    scaleChip.setTooltip(utf("ESCALA: Maior soa aberta e alegre, Menor natural mais triste; Dórica é jazzy, Frígia sombria, Lídia sonhadora. Vale no próximo GERAR: os acordes de agora ficam. O cadeado trava a escala no ALEATÓRIO."));
    styleChip.setTooltip(utf("ESTILO: o gênero decide os caminhos de acordes, quantos acordes cabem no loop, as transições (ii-V no Jazz e no R&B), o groove e o swing. Trocar agora só recolore os mesmos acordes; o caminho novo vem no GERAR."));
    moodChip.setTooltip(utf("VIBE: puxa a progressão para um clima (sombrio, romântico, épico...) e muda quais acordes de fora do tom aparecem. Trocar agora só recolore os mesmos acordes; o resto vem no GERAR."));

    for (auto* b : { &beatButton, &keyboardButton, &historyButton, &settingsButton }) { b->setMouseCursor(juce::MouseCursor::PointingHandCursor); content.addAndMakeVisible(*b); }
    beatButton.setTooltip(utf("Batida de referência: toca junto com o play para ouvir os acordes com ritmo. Não vai no MIDI nem no WAV."));
    keyboardButton.setTooltip(utf("Teclado MIDI: Notas (normal), Acordes do tom (cada tecla vira um acorde da escala) ou Teclas brancas (C a B = graus I a VII)."));
    historyButton.setTooltip(utf("Histórico: volta para uma das últimas progressões geradas."));
    settingsButton.setTooltip(utf("Configurações: BPM manual, tamanho da janela, licença e atualizações."));
    beatButton.onClick = [this] { showBeatMenu(); };
    keyboardButton.onClick = [this] { showKeyModeMenu(); };
    historyButton.onClick = [this] { showHistory(); };
    settingsButton.onClick = [this] { showSettings(); };

    syncPill.dot = true;
    syncPill.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    syncPill.setTooltip(utf("SYNC: com a DAW tocando, o Chord Code segue a timeline dela (o loop cai certinho nos compassos do projeto) e usa o BPM dela. Clique para ligar ou desligar."));
    syncPill.onClick = [this] { setParam("bpmSync", param("bpmSync") ? 0 : 1); updateHeader(); };
    midiOutPill.text = "MIDI OUT";
    midiOutPill.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    midiOutPill.setTooltip(utf("MIDI OUT: manda as notas do loop para a DAW enquanto toca, para gravar numa faixa MIDI ou tocar outro instrumento. No Ableton, escolha o Chord Code em MIDI From na faixa de destino."));
    midiOutPill.onClick = [this] { setParam("midiOut", param("midiOut") ? 0 : 1); updateHeader(); };
    linkPill.dot = true;
    linkPill.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    linkPill.setTooltip(utf("LINK: manda o loop (tom, escala, acordes e BPM) para um canal. No Melody Code, escolha o mesmo canal e a melodia nasce em cima destes acordes. Clique para escolher o canal."));
    linkPill.onClick = [this] { showLinkMenu(); };
    content.addAndMakeVisible(syncPill);
    content.addAndMakeVisible(midiOutPill);
    content.addAndMakeVisible(linkPill);

    // ---- editor
    barsControl.items = { "2", "4", "8" };
    barsControl.setTooltip(utf("Tamanho do loop em compassos. De 4 para 8 o loop ganha uma resposta: a segunda metade repete a primeira e fecha diferente, ou vira uma frase nova."));
    barsControl.onSelect = [this](int i) { static constexpr int bars[] { 2, 4, 8 }; pro.setBars(bars[i]); refresh(); };
    layerControl.items = { "Tudo", "Acordes", "Baixo", "Separado" };
    layerControl.itemHelp = { utf("TUDO: toca e exporta os acordes com o baixo."), utf("ACORDES: só as notas de cima, sem o baixo. Bom para levar o baixo para outro instrumento."), utf("BAIXO: só a nota mais grave de cada acorde, para um 808 ou um baixo."),
                              utf("SEPARADO: tudo, com o baixo à parte. O MIDI sai em duas faixas (Acordes e Baixo) e, no MIDI OUT, o baixo vai no canal 2.") };
    layerControl.setTooltip(utf("O que toca, sai no MIDI OUT e é exportado: tudo, só os acordes, só o baixo, ou tudo com o baixo numa faixa separada."));
    layerControl.onSelect = [this](int i) { setParam("layer", i); refresh(); };
    for (auto* c : { &barsControl, &layerControl }) content.addAndMakeVisible(*c);

    content.addAndMakeVisible(roll);
    roll.onSelect = [this](int i) {   // the cue moves to the chord; a loop that is playing jumps there
        select(i);
        const auto p = pro.getProgression();
        if (i >= 0 && i < p.chordCount) pro.cueTo(p.chords[(size_t) i].start);
        grabKeyboardFocus();
    };
    roll.onRegenerate = [this](int i) { pro.regenerateChord(i); refresh(); };
    roll.onLock = [this](int i) { pro.toggleLock(i); refresh(); };
    roll.onMenu = [this](int i) { select(i); showBlockMenu(i); };
    roll.onMoveBoundary = [this](int i, double beat) { pro.moveBoundary(i, beat); refresh(); };
    roll.onSetNotes = [this](int i, std::vector<int> notes) { pro.setChordNotes(i, std::move(notes)); refresh(); };

    playButton.setTooltip(utf("PLAY / STOP (ou ESPAÇO): toca a partir do acorde escolhido. Com SYNC ligado e a DAW tocando, quem manda é a DAW."));
    stopButton.setTooltip(utf("STOP: tocando, para e volta para onde o play começou. Já parado, volta para o começo do loop."));
    previewButton.setTooltip(utf("Som de prévia: liga ou desliga o som do próprio Chord Code. Desligado, só o MIDI OUT toca (pelo instrumento da sua DAW)."));
    playButton.onClick = [this] { pro.togglePlay(); grabKeyboardFocus(); };
    stopButton.onClick = [this] { pro.stopButton(); grabKeyboardFocus(); };
    previewButton.onClick = [this] { setParam("previewOn", param("previewOn") ? 0 : 1); refresh(); };
    for (auto* b : { &playButton, &stopButton, &previewButton }) { b->setMouseCursor(juce::MouseCursor::PointingHandCursor); content.addAndMakeVisible(*b); }
    overview.setTooltip(utf("O loop inteiro: cada bloco é um acorde, na cor da função dele (laranja tônica, areia subdominante, rosa dominante). Clique para escolher um acorde."));
    overview.onSelect = [this](int i) { select(i); };
    content.addAndMakeVisible(overview);

    masterKnob.setTooltip(utf("MASTER: o volume final do Chord Code, depois dos efeitos. Duplo clique volta para 0 dB. O medidor mostra o pico de cada lado."));
    masterKnob.level = [this](int ch) { return pro.meterLevel(ch); };
    content.addAndMakeVisible(masterKnob);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.apvts, "master", masterKnob);
    masterKnob.setDoubleClickReturnValue(true, 0.0);

    // ---- pages
    pageTabs.items = { "ACORDES", "FX" };
    pageTabs.itemHelp = { utf("ACORDES: o loop, o piano roll e os knobs de geração."), utf("FX: filtro, saturação, compressor, estéreo, delay e reverb, com presets prontos.") };
    pageTabs.selected = 0;
    pageTabs.onSelect = [this](int i) { showFxPage(i == 1); };
    pageTabs.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    content.addAndMakeVisible(pageTabs);
    content.addChildComponent(fxPage);

    // ---- inspector
    formControl.items = { "Fechado", "Aberto", "Drop 2", "Spread" };
    formControl.itemHelp = { utf("FECHADO: notas juntas, dentro de uma oitava. Soa firme e compacto."),
                             utf("ABERTO: notas espalhadas por mais de uma oitava. Soa grande."),
                             utf("DROP 2: a segunda nota de cima desce uma oitava. O som clássico do piano de jazz e do R&B."),
                             utf("SPREAD: bem espalhado, do grave ao agudo. Para pads e cinema.") };
    formControl.setTooltip(utf("FORMA deste acorde. Clique de novo na forma escolhida para voltar à forma geral."));
    formControl.onSelect = [this](int i) {
        static constexpr ccp::Voicing forms[] { ccp::Voicing::closed, ccp::Voicing::open, ccp::Voicing::drop2, ccp::Voicing::spread };
        const auto c = pro.getProgression().chords[(size_t) selected];
        const int f = (int) forms[i];
        pro.setChordShape(selected, c.form == f ? -1 : f, c.inversion, c.octave);
        refresh();
    };
    inversionControl.items = { "Raiz", utf("1ª"), utf("2ª") };
    inversionControl.setTooltip(utf("INVERSÃO: qual nota fica no baixo. Raiz é a nota que dá nome ao acorde; 1ª põe a terça embaixo, 2ª a quinta."));
    inversionControl.onSelect = [this](int i) { const auto c = pro.getProgression().chords[(size_t) selected]; pro.setChordShape(selected, c.form, i, c.octave); refresh(); };
    octaveControl.items = { utf("−1"), "0", "+1" };
    octaveControl.setTooltip(utf("OITAVA: sobe ou desce o acorde inteiro uma oitava."));
    octaveControl.onSelect = [this](int i) { const auto c = pro.getProgression().chords[(size_t) selected]; pro.setChordShape(selected, c.form, c.inversion, i - 1); refresh(); };
    for (auto* c : { &formControl, &inversionControl, &octaveControl }) content.addAndMakeVisible(*c);
    for (size_t i = 0; i < alternativeRows.size(); ++i) {
        auto& row = alternativeRows[i];
        row.setMouseCursor(juce::MouseCursor::PointingHandCursor);
        row.setTooltip(utf("TROCAR POR: acordes que cabem neste lugar. Clique para trocar; dê play para ouvir no loop."));
        row.onPick = [this, i] { if (i < alternatives.size()) { pro.replaceChord(selected, alternatives[i].chord); refresh(); } };
        content.addAndMakeVisible(row);
    }
    grooveField.label = "GROOVE";
    grooveField.setTooltip(utf("GROOVE: como os acordes são tocados (ritmo, arpejo, strum). Automático usa o groove do gênero: comping no Jazz, groove de R&B, tamborzão no Funk... Vale para o play, o MIDI e o WAV."));
    grooveField.onStep = [this](int d) { stepParam("rhythm", d); refresh(); };
    grooveField.onOpen = [this] { showChoiceMenu("rhythm", grooveField, [this] { refresh(); }); };
    soundField.label = utf("SOM DE PRÉVIA");
    soundField.setTooltip(utf("Timbre do som de prévia e do WAV. O MIDI é o mesmo para qualquer timbre."));
    soundField.onStep = [this](int d) { stepParam("timbre", d); refresh(); };
    soundField.onOpen = [this] { showChoiceMenu("timbre", soundField, [this] { refresh(); }); };
    for (auto* f : { &grooveField, &soundField }) { f->setMouseCursor(juce::MouseCursor::PointingHandCursor); content.addAndMakeVisible(*f); }

    // ---- knobs
    movementKnob.title = "MOVIMENTO"; movementKnob.minLabel = "PARADO"; movementKnob.maxLabel = utf("MÁXIMO");
    movementKnob.levels = { "Parado", "Leve", "Normal", "Muito", utf("Máximo") };
    movementKnob.levelHelp = { utf("um acorde por compasso"), utf("menos trocas que o gênero costuma ter"), utf("o ritmo de troca típico do gênero"), utf("mais transições e alternâncias"), utf("dois acordes por compasso, com ii-V e passagens") };
    movementKnob.setTooltip(utf("MOVIMENTO: quantas vezes os acordes trocam no loop. Mais movimento traz transições (o acorde que prepara o próximo), alternâncias e suspensões. Vale no próximo GERAR."));
    complexityKnob.title = "COMPLEXIDADE"; complexityKnob.minLabel = "AUTO"; complexityKnob.maxLabel = "JAZZ";
    complexityKnob.levels = { "Auto", "Simples", "Colorido", "Rico", "Sofisticado" };
    complexityKnob.levelHelp = { utf("o gênero escolhe"), utf("tríades"), utf("add9, sus e sextas"), utf("sétimas e nonas"), utf("nonas, onzes e trezes, como no jazz") };
    complexityKnob.setTooltip(utf("COMPLEXIDADE: a cor de cada acorde, das tríades aos acordes de jazz. Muda na hora sem trocar a base: C continua C (C, Cmaj7, Cmaj9...)."));
    tensionKnob.title = utf("TENSÃO"); tensionKnob.minLabel = "AUTO"; tensionKnob.maxLabel = "ALTA";
    tensionKnob.levels = { "Auto", "Nenhuma", "Leve", utf("Média"), "Alta" };
    tensionKnob.levelHelp = { utf("o que o gênero costuma usar"), utf("só acordes da escala"), utf("um empréstimo comum, como o V maior no tom menor"), utf("dominantes secundárias e ii-V"), utf("substitutos de trítono, diminutos e empréstimos raros") };
    tensionKnob.setTooltip(utf("TENSÃO: quanto a progressão sai da escala para criar surpresa e preparar os acordes. Vale no próximo GERAR."));
    richnessKnob.title = "RIQUEZA"; richnessKnob.minLabel = "ENXUTO"; richnessKnob.maxLabel = "ENORME";
    richnessKnob.levels = { "Enxuto", "Normal", "Cheio", "Enorme" };
    richnessKnob.levelHelp = { utf("baixo e três vozes"), utf("o voicing do gênero"), utf("oitava no grave"), utf("oitava e quinta no grave, nota dobrada no agudo") };
    richnessKnob.setTooltip(utf("RIQUEZA: quantas notas cada acorde tem, sem mudar a harmonia."));
    humanizeKnob.title = "HUMANIZAR"; humanizeKnob.minLabel = "OFF"; humanizeKnob.maxLabel = "AO VIVO";
    humanizeKnob.levels = { "Off", "Leve", utf("Médio"), "Solto" };
    humanizeKnob.levelHelp = { utf("tudo no grid"), utf("pequenas variações de força e tempo"), utf("strum e tempo mais soltos"), utf("como alguém tocando ao vivo") };
    humanizeKnob.setTooltip(utf("HUMANIZAR: tira o som de máquina com pequenas variações de tempo, força e strum. O swing vem do gênero."));
    movementKnob.onChange = [this](int v) { setParam("movement", v); refresh(); };
    complexityKnob.onChange = [this](int v) { setParam("complexity", v == 0 ? (int) ccp::Complexity::automatic : v - 1); pro.rebuildForSettings(); refresh(); };
    tensionKnob.onChange = [this](int v) { static constexpr ccp::Tension map[] { ccp::Tension::standard, ccp::Tension::none, ccp::Tension::soft, ccp::Tension::medium, ccp::Tension::high };
                                           setParam("tension", (int) map[v]); refresh(); };
    richnessKnob.onChange = [this](int v) { setParam("richness", v); pro.revoiceForSettings(); refresh(); };
    humanizeKnob.onChange = [this](int v) { setParam("humanize", v); refresh(); };
    for (auto* k : { &movementKnob, &complexityKnob, &tensionKnob, &richnessKnob, &humanizeKnob }) { k->setMouseCursor(juce::MouseCursor::PointingHandCursor); content.addAndMakeVisible(*k); }

    // ---- actions
    variationButton.setTooltip(utf("VARIAÇÃO: mantém o ritmo e o clima e troca alguns acordes por outros com a mesma função. Os travados ficam."));
    randomButton.setTooltip(utf("ALEATÓRIO: sorteia tom, escala, estilo, vibe, complexidade e tensão (menos o que tiver cadeado) e gera um loop novo."));
    generateButton.setTooltip(utf("GERAR: um loop novo com o estilo, a vibe e os knobs escolhidos. Acordes travados ficam no lugar."));
    variationButton.onClick = [this] { pro.variation(); refresh(); };
    randomButton.onClick = [this] { pro.randomize(); refresh(); };
    generateButton.onClick = [this] { pro.generate(); refresh(); };
    for (auto* b : { &variationButton, &randomButton, &generateButton }) { b->setMouseCursor(juce::MouseCursor::PointingHandCursor); content.addAndMakeVisible(*b); }
    midiTile.text = "MIDI"; wavTile.text = "WAV";
    midiTile.setTooltip(utf("Arraste para a timeline da DAW para levar o MIDI do loop (com groove, humanizar e camada). Clique para salvar o arquivo."));
    wavTile.setTooltip(utf("Arraste para a DAW para levar o áudio do loop com o som de prévia. Clique para salvar o arquivo."));
    midiTile.dragAction = [this] { exportDrag(ExportKind::midi); };
    midiTile.clickAction = [this] { saveFile(ExportKind::midi); };
    wavTile.dragAction = [this] { exportDrag(ExportKind::wav); };
    wavTile.clickAction = [this] { saveFile(ExportKind::wav); };
    for (auto* t : { &midiTile, &wavTile }) { t->setMouseCursor(juce::MouseCursor::DraggingHandCursor); content.addAndMakeVisible(*t); }
    content.addAndMakeVisible(help);

    addChildComponent(overlay);
    overlay.onDismiss = [this] { content.setEnabled(true); };
    license->addChangeListener(this);

    refresh();
    updateHelp();
    startTimerHz(30);
    juce::MessageManager::callAsync([safe = juce::Component::SafePointer<ChordCodeProEditor>(this)] {
        if (safe != nullptr) safe->checkLicense();
    });
    if (const auto fake = juce::SystemStats::getEnvironmentVariable("CHORDCODE_FAKE_UPDATE", {}); fake.isNotEmpty())
        setUpdateAvailable(true);
    else
        backgroundUpdateCheck.start(JucePlugin_VersionString,
            [safe = juce::Component::SafePointer<ChordCodeProEditor>(this)](UpdateChecker::Result result) {
                if (safe != nullptr && result.succeeded) safe->setUpdateAvailable(result.updateAvailable);
            });
}

ChordCodeProEditor::~ChordCodeProEditor() {
    stopTimer();
    license->removeChangeListener(this);
    updateChecker.cancelAndWait();
    backgroundUpdateCheck.cancelAndWait();
    chooser.reset();
    pro.armCapture(-1);
    setLookAndFeel(nullptr);
}

int ChordCodeProEditor::param(const char* id) const { return (int) std::lround(*pro.apvts.getRawParameterValue(id)); }

void ChordCodeProEditor::setParam(const char* id, int index) {
    if (auto* parameter = pro.apvts.getParameter(id))
        parameter->setValueNotifyingHost(parameter->convertTo0to1((float) index));
}

void ChordCodeProEditor::stepParam(const char* id, int delta) {
    if (auto* choice = dynamic_cast<juce::AudioParameterChoice*>(pro.apvts.getParameter(id))) {
        const int n = choice->choices.size();
        setParam(id, ((choice->getIndex() + delta) % n + n) % n);
    }
}

void ChordCodeProEditor::showChoiceMenu(const char* id, juce::Component& target, std::function<void()> after) {
    auto* choice = dynamic_cast<juce::AudioParameterChoice*>(pro.apvts.getParameter(id));
    if (choice == nullptr) return;
    juce::PopupMenu menu;
    menu.setLookAndFeel(&laf);
    for (int i = 0; i < choice->choices.size(); ++i)
        menu.addItem(i + 1, AMUI::displayCase(choice->choices[i]), true, i == choice->getIndex());
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    const juce::String paramId(id);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target).withParentComponent(this),
        [safe, paramId, after](int result) {
            if (safe == nullptr || safe->menuClosedBySpace()) return;
            if (result <= 0) return;
            safe->setParam(paramId.toRawUTF8(), result - 1);
            if (after) after();
        });
}

void ChordCodeProEditor::showBlockMenu(int i) {
    const auto p = pro.getProgression();
    if (i < 0 || i >= p.chordCount) return;
    juce::PopupMenu menu, swap;
    menu.setLookAndFeel(&laf);
    menu.addSectionHeader(utf(p.chords[(size_t) i].name.c_str()));
    menu.addItem(1, utf("Ouvir"));
    menu.addItem(2, utf("Trocar só este acorde"), !pro.isLocked(i));
    menu.addItem(3, pro.isLocked(i) ? utf("Destravar") : utf("Travar"));
    menu.addSeparator();
    menu.addItem(4, utf("Dividir em dois (o segundo prepara o próximo)"), p.chordCount < ccp::maxChords && p.chords[(size_t) i].length >= 1.0);
    menu.addItem(5, utf("Remover (o anterior ocupa o tempo)"), p.chordCount > 1);
    menu.addItem(6, pro.armedSlot() == i ? utf("Cancelar gravação do teclado MIDI") : utf("Gravar do teclado MIDI (toque o acorde)"));
    // every chord of the scale, then any root and quality
    const auto all = pro.allChordChoices(i);
    const auto scale = ccp::HarmonyEngine::scaleNotes(p.settings.key, p.settings.scale);
    for (int d = 0; d < 7; ++d)
        for (int k : { 0, 1 }) {
            const auto c = ccp::HarmonyEngine::buildChord(p.settings, d, k == 0 ? ccp::ChordKind::triad : ccp::ChordKind::seventh);
            swap.addItem(100 + d * 2 + k, utf(c.name.c_str()) + "   " + romanNumeral(c, p.settings.key));
        }
    juce::PopupMenu chromatic;
    for (int root = 0; root < 12; ++root) {
        juce::PopupMenu qualities;
        for (int q = 0; q < ccp::chromaticQualityCount; ++q) qualities.addItem(1000 + root * 100 + q, juce::String(noteNames[root]) + utf(ccp::chromaticQualitySuffix(q)));
        chromatic.addSubMenu(noteNames[root], qualities);
    }
    swap.addSeparator();
    swap.addSubMenu(utf("Qualquer acorde"), chromatic);
    menu.addSubMenu(utf("Trocar por..."), swap);
    (void) scale; (void) all;
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withParentComponent(this).withMousePosition(), [safe, i](int r) {
        if (safe == nullptr || safe->menuClosedBySpace()) return;
        if (r <= 0) return;
        auto& pr = safe->pro;
        const auto prog = pr.getProgression();
        if (r == 1) pr.audition(i);
        else if (r == 2) pr.regenerateChord(i);
        else if (r == 3) pr.toggleLock(i);
        else if (r == 4) pr.splitChord(i);
        else if (r == 5) { pr.removeChord(i); safe->selected = juce::jmax(0, i - 1); }
        else if (r == 6) pr.armCapture(i);
        else if (r >= 1000) pr.replaceChord(i, ccp::HarmonyEngine::buildChromaticChord(prog.settings, (r - 1000) / 100, (r - 1000) % 100));
        else if (r >= 100) pr.replaceChord(i, ccp::HarmonyEngine::buildChord(prog.settings, (r - 100) / 2, (r - 100) % 2 == 0 ? ccp::ChordKind::triad : ccp::ChordKind::seventh));
        safe->refresh();
    });
}

// The space bar belongs to the Chord Code only while its window is the one in front: minimized,
// hidden behind another plugin or with the DAW focused, the key goes to the DAW.
bool ChordCodeProEditor::ownsKeyboard() const {
    if (! isShowing() || ! juce::Process::isForegroundProcess()) return false;
    auto* peer = getPeer();
    return peer != nullptr && ! peer->isMinimised() && peer->isFocused();
}

bool ChordCodeProEditor::keyPressed(const juce::KeyPress& key) {
    if (key == juce::KeyPress::spaceKey && ! key.getModifiers().isAnyModifierKeyDown()) {
        if (! ownsKeyboard()) return false;
        pro.togglePlay();
        return true;
    }
    return false;
}

// A menu answers the space bar by picking the highlighted item (it was splitting chords and
// loading the history while playing). In the Chord Code, space is always play / stop.
bool ChordCodeProEditor::menuClosedBySpace() {
    if (! juce::KeyPress::isKeyCurrentlyDown(juce::KeyPress::spaceKey)) return false;
    pro.togglePlay();
    grabKeyboardFocus();
    return true;
}

void ChordCodeProEditor::select(int i) {
    const auto p = pro.getProgression();
    selected = juce::jlimit(0, juce::jmax(0, p.chordCount - 1), i);
    alternatives = pro.alternatives(selected);
    refresh();
}

void ChordCodeProEditor::updateHeader() {
    const auto p = pro.getProgression();
    keyChip.value = param("key") >= 12 ? utf("Auto · ") + noteNames[(size_t) ((p.settings.key % 12 + 12) % 12)] : juce::String(noteNames[juce::jlimit(0, 11, param("key"))]);
    scaleChip.value = (param("scale") >= (int) ccp::ScaleType::count ? utf("Auto · ") : juce::String()) + AMUI::displayCase(utf(ccp::scaleName(p.settings.scale)));
    styleChip.value = AMUI::displayCase(utf(ccp::styleName((ccp::Style) param("style"))));
    moodChip.value = AMUI::displayCase(utf(ccp::moodName((ccp::Mood) param("mood"))));
    const std::array<ccui::ChoiceChip*, 4> chips { &keyChip, &scaleChip, &styleChip, &moodChip };
    for (int i = 0; i < 4; ++i) { chips[(size_t) i]->locked = pro.isOptionLocked(i); chips[(size_t) i]->repaint(); }
    const bool sync = param("bpmSync") != 0;
    syncPill.text = (sync ? utf("SYNC · ") : utf("BPM · ")) + juce::String(juce::roundToInt(pro.hostBpm())) + " BPM";
    if (!sync) syncPill.text = juce::String(juce::roundToInt(pro.hostBpm())) + utf(" BPM · LIVRE");
    syncPill.live = sync && pro.isHostDriving();
    syncPill.on = false;
    syncPill.repaint();
    midiOutPill.on = param("midiOut") != 0;
    midiOutPill.repaint();
    const int link = param("link");
    linkPill.text = link > 0 ? utf("LINK · ") + juce::String(link) : juce::String("LINK");
    linkPill.live = link > 0;
    linkPill.repaint();
    beatButton.setOn(param("beat") != 0);
    keyboardButton.setOn(param("keyMode") != 0 || pro.armedSlot() >= 0);
}

void ChordCodeProEditor::refresh() {
    const auto p = pro.getProgression();
    selected = juce::jlimit(0, juce::jmax(0, p.chordCount - 1), selected);
    if (p.identity != shownIdentity) { shownIdentity = p.identity; alternatives = pro.alternatives(selected); }
    roll.progression = p;
    if (p.identity != rangeIdentity) { rangeIdentity = p.identity; roll.fitRange(); }
    roll.selected = selected;
    roll.armed = pro.armedSlot();
    for (int i = 0; i < ccp::maxChords; ++i) roll.locked[(size_t) i] = pro.isLocked(i);
    roll.repaint();
    overview.progression = p;
    overview.selected = selected;
    overview.repaint();
    barsControl.selected = p.bars == 2 ? 0 : (p.bars == 8 ? 2 : 1);
    layerControl.selected = param("layer");
    barsControl.repaint(); layerControl.repaint();

    const auto& c = p.chords[(size_t) selected];
    formControl.selected = c.form == (int) ccp::Voicing::closed ? 0 : c.form == (int) ccp::Voicing::open ? 1 : c.form == (int) ccp::Voicing::drop2 ? 2 : c.form == (int) ccp::Voicing::spread ? 3 : -1;
    inversionControl.selected = c.inversion;
    octaveControl.selected = c.octave + 1;
    for (auto* s : { &formControl, &inversionControl, &octaveControl }) s->repaint();
    for (size_t i = 0; i < alternativeRows.size(); ++i) {
        auto& row = alternativeRows[i];
        row.setVisible(i < alternatives.size());
        if (i < alternatives.size()) { row.name = utf(alternatives[i].chord.name.c_str()); row.reason = utf(alternatives[i].reason.c_str()); row.repaint(); }
    }
    grooveField.label = pro.isRhythmAutomatic() ? utf("GROOVE · AUTO") : utf("GROOVE");
    grooveField.value = AMUI::displayCase(utf(ccp::rhythmName(pro.effectiveRhythm())));
    soundField.value = AMUI::displayCase(utf(ccp::timbreName((ccp::Timbre) param("timbre"))));
    grooveField.repaint(); soundField.repaint();
    previewButton.setOn(param("previewOn") != 0);
    roll.playhead = overview.playhead = pro.playPosition();
    lastPlaying = pro.isSequencePlaying();
    playButton.setOn(lastPlaying);

    movementKnob.value = param("movement");
    { const int cx = param("complexity"); complexityKnob.value = cx == (int) ccp::Complexity::automatic ? 0 : cx + 1; }
    { const int t = param("tension"); static constexpr int map[] { 0, 2, 3, 4, 1 }; tensionKnob.value = map[juce::jlimit(0, 4, t)]; }
    richnessKnob.value = param("richness");
    humanizeKnob.value = param("humanize");
    for (auto* k : { &movementKnob, &complexityKnob, &tensionKnob, &richnessKnob, &humanizeKnob }) k->repaint();
    updateHeader();
    repaint();
}

void ChordCodeProEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(background));
    g.addTransform(juce::AffineTransform::scale(uiScale()));
    const auto full = juce::Rectangle<float>(0.0f, 0.0f, (float) designWidth, (float) designHeight);
    g.setColour(juce::Colour(background));
    g.fillRect(full);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff1b130c), full.getCentreX(), -110.0f, juce::Colour(background), full.getCentreX(), 420.0f, true));
    g.fillRect(full);
    g.setColour(juce::Colour(0xff1a1e26));
    g.fillRect(0.0f, 68.0f, full.getWidth(), 1.0f);

    // logo
    auto mark = juce::Rectangle<float>(24.0f, 19.0f, 30.0f, 30.0f);
    g.setGradientFill(accentGradient(mark));
    g.fillRoundedRectangle(mark, 8.0f);
    {   // the Chord Code mark: four bars (Assets/Brand/chord-code-pro-icon.svg, 38 x 38)
        const float u = mark.getWidth() / 38.0f;
        g.setColour(juce::Colour(0xff160904));
        const float bars[][3] { { 8.0f, 14.0f, 10.0f }, { 14.5f, 9.0f, 20.0f }, { 21.0f, 12.0f, 14.0f }, { 27.5f, 7.0f, 24.0f } };
        for (const auto& b : bars) g.fillRoundedRectangle(mark.getX() + b[0] * u, mark.getY() + b[1] * u, 3.5f * u, b[2] * u, 1.75f * u);
    }
    const auto logoFont = font(22.0f, true);
    g.setFont(logoFont);
    g.setColour(juce::Colour(textPrimary));
    g.drawText("CHORD", 66, 14, 120, 40, juce::Justification::centredLeft);
    const int codeX = 66 + juce::GlyphArrangement::getStringWidthInt(logoFont, "CHORD") + 7;
    g.setColour(juce::Colour(orangeBrand));
    g.drawText("CODE", codeX, 14, 120, 40, juce::Justification::centredLeft);

    auto panel = [&g](juce::Rectangle<int> r) {
        g.setColour(juce::Colour(panelFill));
        g.fillRoundedRectangle(r.toFloat(), 16.0f);
        g.setColour(juce::Colour(panelLine));
        g.drawRoundedRectangle(r.toFloat().reduced(0.5f), 16.0f, 1.0f);
    };
    panel(editorPanel); panel(inspectorPanel); panel(knobPanel); panel(actionPanel);

    const auto p = pro.getProgression();
    // editor title
    {
        const float x = (float) editorPanel.getX() + 26.0f, y = (float) editorPanel.getY() + 22.0f;
        g.setColour(juce::Colour(ink));
        g.setFont(labelFont(13.0f));
        g.drawText(utf("PROGRESSÃO"), juce::Rectangle<float>(x, y, 120.0f, 30.0f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(textQuiet));
        g.drawText(juce::String(p.chordCount) + utf(" ACORDES  ·  ") + juce::String(p.bars) + utf(" COMPASSOS  ·  ") + AMUI::displayCase(utf(ccp::styleName(p.settings.style))).toUpperCase(),
                   juce::Rectangle<float>(x + 128.0f, y, 480.0f, 30.0f), juce::Justification::centredLeft, false);
        g.setColour(juce::Colour(0xff1c2029));
        g.fillRect((float) editorPanel.getX() + 20.0f, (float) editorPanel.getY() + 512.0f, (float) editorPanel.getWidth() - 40.0f, 1.0f);
        // transport texts
        const float ty = (float) editorPanel.getY() + 524.0f;
        const double pos = pro.playPosition();
        juce::String posText = "1.1.1";
        if (pos >= 0.0) {
            const int bar = (int) (pos / 4.0) + 1, beat = (int) std::fmod(pos, 4.0) + 1, sixteenth = (int) (std::fmod(pos, 1.0) * 4.0) + 1;
            posText = juce::String(bar) + "." + juce::String(beat) + "." + juce::String(sixteenth);
        }
        overline(g, utf("POSIÇÃO"), { x + 168.0f, ty + 6.0f, 100.0f, 14.0f }, juce::Colour(textQuiet), 11.0f);
        g.setColour(juce::Colour(textPrimary));
        g.setFont(semi(22.0f));
        g.drawText(posText, juce::Rectangle<float>(x + 168.0f, ty + 22.0f, 100.0f, 30.0f), juce::Justification::centredLeft, false);
        const float dx = (float) editorPanel.getRight() - 26.0f - 170.0f - 110.0f;
        overline(g, utf("DURAÇÃO"), { dx, ty + 6.0f, 96.0f, 14.0f }, juce::Colour(textQuiet), 11.0f);
        g.setColour(juce::Colour(textPrimary));
        g.setFont(semi(22.0f));
        g.drawText(juce::String(p.bars) + " comp.", juce::Rectangle<float>(dx, ty + 22.0f, 106.0f, 30.0f), juce::Justification::centredLeft, false);
    }
    // inspector
    {
        const auto& c = p.chords[(size_t) juce::jlimit(0, p.chordCount - 1, selected)];
        const float x = (float) inspectorPanel.getX() + 26.0f, y = (float) inspectorPanel.getY();
        const float w = (float) inspectorPanel.getWidth() - 52.0f;
        overline(g, "ACORDE " + juce::String(selected + 1) + " DE " + juce::String(p.chordCount) + (c.transition ? utf("  ·  TRANSIÇÃO") : juce::String()) + (c.edited ? utf("  ·  EDITADO") : juce::String()),
                 { x, y + 20.0f, w, 16.0f }, juce::Colour(textSecondary), 12.0f);
        g.setColour(juce::Colour(textPrimary));
        g.setFont(font(44.0f, true));
        g.drawFittedText(utf(c.name.c_str()), juce::Rectangle<int>((int) x, (int) y + 40, (int) w - 150, 56), juce::Justification::centredLeft, 1, 0.6f);
        const auto colour = functionColour(c.function);
        const auto badgeText = romanNumeral(c, p.settings.key) + utf(" · ") + functionLabel(c.function);
        const float bw = (float) juce::GlyphArrangement::getStringWidthInt(semi(14.0f), badgeText) + 24.0f;
        const auto badge = juce::Rectangle<float>(x + w - bw, y + 54.0f, bw, 30.0f);
        g.setColour(colour.withAlpha(0.15f));
        g.fillRoundedRectangle(badge, 8.0f);
        g.setColour(colour);
        g.setFont(semi(14.0f));
        g.drawText(badgeText, badge, juce::Justification::centred, false);
        // note chips (pitch classes, lowest first)
        juce::StringArray names;
        for (int i = 0; i < c.noteCount; ++i) { const auto nn = juce::String(noteNames[(size_t) ((c.notes[(size_t) i] % 12 + 12) % 12)]); if (!names.contains(nn)) names.add(nn); }
        const int shown = juce::jmin(6, names.size());
        const float cw = (w - 6.0f * (float) (shown - 1)) / (float) juce::jmax(1, shown);
        for (int i = 0; i < shown; ++i) {
            const auto chip = juce::Rectangle<float>(x + (cw + 6.0f) * (float) i, y + 108.0f, cw, 32.0f);
            fillField(g, chip, false, 8.0f);
            g.setColour(colour);
            g.setFont(semi(14.0f));
            g.drawText(names[i], chip, juce::Justification::centred, false);
        }
        overline(g, "FORMA", { x, y + 160.0f, w, 16.0f });
        overline(g, utf("INVERSÃO"), { x, y + 238.0f, 150.0f, 16.0f });
        overline(g, "OITAVA", { x + w * 0.5f + 8.0f, y + 238.0f, 150.0f, 16.0f });
        overline(g, "TROCAR POR", { x, y + 316.0f, w, 16.0f });
        g.setColour(juce::Colour(0xff1c2029));
        g.fillRect(x, y + 526.0f, w, 1.0f);
        g.fillRect(x + w * 0.5f, y + 540.0f, 1.0f, 44.0f);
    }
}

void ChordCodeProEditor::resized() {
    overlay.setBounds(getLocalBounds());
    if (auto* panel = overlay.getPanel()) overlay.setPanelScale(panelScaleFor(*panel));
    content.setBounds(0, 0, designWidth, designHeight);
    content.setTransform(juce::AffineTransform::scale(uiScale()));

    // header
    pageTabs.setBounds(226, 14, 176, 40);
    int cx = 414;
    for (auto* chip : { &keyChip, &scaleChip, &styleChip, &moodChip }) { chip->setBounds(cx, 14, 136, 40); cx += 144; }
    fxPage.setBounds(0, 68, designWidth, helpArea.getY() - 68);
    int rx = 1576 - 40;
    settingsButton.setBounds(rx, 14, 40, 40); rx -= 8 + 122;
    midiOutPill.setBounds(rx, 14, 122, 40); rx -= 8 + 152;
    syncPill.setBounds(rx, 14, 152, 40); rx -= 8 + 92;
    linkPill.setBounds(rx, 14, 92, 40); rx -= 14 + 40;
    historyButton.setBounds(rx, 14, 40, 40); rx -= 8 + 40;
    keyboardButton.setBounds(rx, 14, 40, 40); rx -= 8 + 40;
    beatButton.setBounds(rx, 14, 40, 40);

    // editor
    const auto e = editorPanel;
    layerControl.setBounds(e.getRight() - 26 - 350, e.getY() + 18, 350, 38);
    barsControl.setBounds(layerControl.getX() - 12 - 150, e.getY() + 18, 150, 38);
    roll.setBounds(e.getX() + 26, e.getY() + 70, e.getWidth() - 52, 430);
    layoutTransport();

    // inspector
    const auto ins = inspectorPanel;
    const int ix = ins.getX() + 26, iw = ins.getWidth() - 52;
    formControl.setBounds(ix, ins.getY() + 180, iw, 40);
    inversionControl.setBounds(ix, ins.getY() + 258, iw / 2 - 8, 38);
    octaveControl.setBounds(ix + iw / 2 + 8, ins.getY() + 258, iw / 2 - 8, 38);
    for (size_t i = 0; i < alternativeRows.size(); ++i) alternativeRows[i].setBounds(ix, ins.getY() + 336 + (int) i * 45, iw, 38);
    grooveField.setBounds(ix, ins.getY() + 540, iw / 2 - 14, 46);
    soundField.setBounds(ix + iw / 2 + 14, ins.getY() + 540, iw / 2 - 14, 46);

    // knobs
    const auto k = knobPanel;
    const int kw = k.getWidth() / 5;
    int i = 0;
    for (auto* knob : { &movementKnob, &complexityKnob, &tensionKnob, &richnessKnob, &humanizeKnob })
        knob->setBounds(k.getX() + kw * i++, k.getY() + 18, kw, 208);

    // actions
    const auto a = actionPanel.reduced(18);
    const int half = (a.getWidth() - 10) / 2;
    variationButton.setBounds(a.getX(), a.getY(), half, 44);
    randomButton.setBounds(a.getX() + half + 10, a.getY(), half, 44);
    generateButton.setBounds(a.getX(), a.getY() + 54, a.getWidth() , 92);
    midiTile.setBounds(a.getX(), a.getBottom() - 44, half, 44);
    wavTile.setBounds(a.getX() + half + 10, a.getBottom() - 44, half, 44);
    help.setBounds(helpArea);
}

// The transport (play, stop, preview, loop bar, MASTER) is shared by both pages: on the FX page it sits in the
// page's transport panel.
void ChordCodeProEditor::layoutTransport() {
    if (fxShown) {
        const auto t = fxPage.transportBounds().translated(0, fxPage.getY());
        const int cy = t.getCentreY();
        playButton.setBounds(t.getX() + 20, cy - 32, 64, 64);
        stopButton.setBounds(t.getX() + 96, cy - 20, 40, 40);
        previewButton.setBounds(t.getX() + 144, cy - 20, 40, 40);
        overview.setBounds(t.getX() + 320, cy - 20, t.getWidth() - 320 - 230, 40);
        masterKnob.setBounds(t.getRight() - 26 - 160, cy - 28, 160, 56);
        for (juce::Component* c : { (juce::Component*) &playButton, (juce::Component*) &stopButton, (juce::Component*) &previewButton, (juce::Component*) &overview, (juce::Component*) &masterKnob })
            c->toFront(false);
        return;
    }
    const auto e = editorPanel;
    const int ty = e.getY() + 524;
    playButton.setBounds(e.getX() + 20, ty - 2, 64, 64);
    stopButton.setBounds(e.getX() + 96, ty + 10, 40, 40);
    previewButton.setBounds(e.getX() + 144, ty + 10, 40, 40);
    // the position text sits after the buttons (painted)
    overview.setBounds(e.getX() + 26 + 168 + 110, ty + 10, e.getWidth() - 52 - 168 - 110 - 300, 40);
    masterKnob.setBounds(e.getRight() - 26 - 160, ty + 2, 160, 56);
}

void ChordCodeProEditor::showFxPage(bool show) {
    fxShown = show;
    pageTabs.selected = show ? 1 : 0;
    pageTabs.repaint();
    fxPage.setVisible(show);
    if (show) fxPage.toFront(false);
    layoutTransport();
    repaint();
}

float ChordCodeProEditor::uiScale() const { return (float) getWidth() / (float) designWidth; }

void ChordCodeProEditor::applyWindowScale(float scale) {
    scale = juce::jlimit(minWindowScale, maxWindowScale, scale);
    setSize(juce::roundToInt(designWidth * defaultWindowScale * scale), juce::roundToInt(designHeight * defaultWindowScale * scale));
}

float ChordCodeProEditor::panelScaleFor(const juce::Component& panel) const {
    const float wanted = uiScale() / defaultWindowScale * panelScaleAt100;
    const float fit = juce::jmin((float) getWidth() * 0.94f / juce::jmax(1.0f, (float) panel.getWidth()),
                                 (float) getHeight() * 0.94f / juce::jmax(1.0f, (float) panel.getHeight()));
    return juce::jmin(wanted, fit);
}

void ChordCodeProEditor::setUpdateAvailable(bool available) {
    updateAvailable = available;
    settingsButton.setOn(available);
}

// The help strip shows the text of whatever is under the mouse (the components' tooltip texts).
void ChordCodeProEditor::updateHelp() {
    juce::String text;
    auto* under = juce::Desktop::getInstance().getMainMouseSource().getComponentUnderMouse();
    if (under != nullptr && (under == this || isParentOf(under)) && !overlay.isVisible()) {
        for (auto* c = under; c != nullptr && c != this; c = c->getParentComponent()) {
            if (auto* knob = dynamic_cast<ccui::SteppedKnob*>(c)) { text = knob->helpText(); break; }
            if (auto* client = dynamic_cast<juce::TooltipClient*>(c)) { text = client->getTooltip(); if (text.isNotEmpty()) break; }
        }
    }
    if (text.isEmpty())
        text = utf("Passe o mouse sobre qualquer controle para ver aqui o que ele faz.");
    help.setText(text);
}

void ChordCodeProEditor::timerCallback() {
    if (pro.applyPendingCapture()) refresh();
    const auto p = pro.getProgression();
    if (p.identity != shownIdentity) refresh();
    const double pos = pro.playPosition();
    if (roll.playhead != pos) {
        roll.playhead = pos; overview.playhead = pos;
        roll.repaint(); overview.repaint();
        repaint(editorPanel.getX(), editorPanel.getY() + 520, 600, 70);
        juce::Rectangle<float> r(editorPanel.toFloat());
        repaint(r.withTrimmedTop(500.0f).transformedBy(juce::AffineTransform::scale(uiScale())).getSmallestIntegerContainer());
    }
    const bool playing = pro.isSequencePlaying();
    if (playing != lastPlaying) { lastPlaying = playing; playButton.setOn(playing); }
    masterKnob.repaint();
    if (roll.armed != pro.armedSlot()) { roll.armed = pro.armedSlot(); roll.repaint(); }
    updateHelp();
    static int headerTicks = 0;
    if (++headerTicks >= 15) { headerTicks = 0; updateHeader(); }
    if (++licenseTicks >= 30 * 60) { licenseTicks = 0; license->revalidate(); }
}

// ---- export ---------------------------------------------------------------------------------

bool ChordCodeProEditor::exportBytes(ExportKind kind, std::vector<uint8_t>& bytes) {
    if (kind == ExportKind::midi) {
        bytes = ccp::MidiFile::bytes(pro.getProgression(), pro.midiOptions());
        return !bytes.empty();
    }
    juce::MemoryBlock wav;
    if (!pro.renderWav(wav)) return false;
    bytes.assign(static_cast<const uint8_t*>(wav.getData()), static_cast<const uint8_t*>(wav.getData()) + wav.getSize());
    return true;
}

juce::File ChordCodeProEditor::writeDragFile(ExportKind kind, juce::String& error) {
    std::vector<uint8_t> bytes;
    if (!exportBytes(kind, bytes)) {
        error = kind == ExportKind::wav ? utf("não foi possível gerar o áudio") : utf("não foi possível gerar o MIDI");
        return {};
    }
    const auto stem = chordFileStem(pro.getProgression());
    const auto extension = kind == ExportKind::wav ? juce::String(".wav") : juce::String(".mid");
    for (const auto& dir : dragFolders()) {
        if (dir.isDirectory())
            for (const auto& old : dir.findChildFiles(juce::File::findFiles, false, "*" + extension))
                if (old.getLastModificationTime() < juce::Time::getCurrentTime() - juce::RelativeTime::days(3)) old.deleteFile();
        auto file = dir.getNonexistentChildFile(stem, extension, false);
        juce::String why;
        if (writeMidiBytes(file, bytes, why)) return file;
        error << dir.getFullPathName() << "  ->  " << why << "\n";
    }
    return {};
}

void ChordCodeProEditor::exportDrag(ExportKind kind) {
    const auto name = kind == ExportKind::wav ? juce::String("WAV") : juce::String("MIDI");
    juce::String error;
    const auto file = writeDragFile(kind, error);
    if (!file.existsAsFile()) {
        showMidiProblem(utf("Não deu pra criar o ") + name,
            utf("O Windows bloqueou a gravação do arquivo em todas as pastas que o Chord Code tentou.\n\n") + error.trim()
            + utf("\n\nSe o \"Acesso controlado a pastas\" do Windows Defender estiver ligado, libere a sua DAW e o Chord Code nele."));
        return;
    }
    const bool started = juce::DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false, this);
    if (!started) {
        file.revealToUser();
        showMidiProblem(name + " pronto", utf("Abrimos a pasta com o arquivo:\n") + file.getFileName() + utf("\n\nArraste ele da pasta direto para a timeline da sua DAW."));
    }
}

void ChordCodeProEditor::showMidiProblem(const juce::String& title, const juce::String& message) {
    auto options = juce::MessageBoxOptions().withIconType(juce::MessageBoxIconType::NoIcon).withTitle(title)
        .withMessage(message).withButton("OK").withAssociatedComponent(this);
    juce::AlertWindow::showAsync(options, nullptr);
}

void ChordCodeProEditor::saveFile(ExportKind kind) {
    const bool isWav = kind == ExportKind::wav;
    const auto name = isWav ? juce::String("WAV") : juce::String("MIDI");
    const auto extension = isWav ? juce::String("wav") : juce::String("mid");
    const auto stem = chordFileStem(pro.getProgression());
    auto startDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    if (!startDir.isDirectory()) startDir = juce::File::getSpecialLocation(juce::File::userHomeDirectory);
    chooser = std::make_unique<juce::FileChooser>(isWav ? utf("Salvar loop em WAV") : utf("Salvar loop em MIDI"),
                                                  startDir.getChildFile(stem + "." + extension), "*." + extension);
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe, kind, name, extension](const juce::FileChooser& fc) {
            if (safe == nullptr) return;
            const auto chosen = fc.getResult();
            if (chosen == juce::File {}) return;
            const auto file = chosen.withFileExtension(extension);
            std::vector<uint8_t> bytes;
            if (!safe->exportBytes(kind, bytes)) { safe->showMidiProblem(utf("Não deu pra salvar o ") + name, utf("O arquivo não pôde ser gerado.")); return; }
            juce::String why;
            if (writeMidiBytes(file, bytes, why)) return;
            juce::String error;
            const auto fallback = safe->writeDragFile(kind, error);
            if (fallback.existsAsFile()) {
                fallback.revealToUser();
                safe->showMidiProblem(name + " salvo em outra pasta", utf("O Windows não deixou salvar em:\n") + file.getFullPathName() + "\n(" + why + ")"
                    + utf("\n\nSalvamos aqui e abrimos a pasta:\n") + fallback.getFullPathName());
            } else {
                safe->showMidiProblem(utf("Não deu pra salvar o ") + name, file.getFullPathName() + "\n(" + why + ")\n\n" + error.trim());
            }
        });
}

// ---- menus ----------------------------------------------------------------------------------

void ChordCodeProEditor::showKeyModeMenu() {
    juce::PopupMenu menu;
    menu.setLookAndFeel(&laf);
    const int current = (int) pro.keyMode();
    menu.addSectionHeader("O QUE O TECLADO MIDI TOCA");
    menu.addItem(1, utf("Notas (cada tecla é uma nota)"), true, current == 0);
    menu.addItem(2, utf("Acordes do tom (a tecla vira o acorde da escala)"), true, current == 1);
    menu.addItem(3, utf("Teclas brancas (C D E F G A B = graus I a VII)"), true, current == 2);
    menu.addSeparator();
    menu.addItem(4, pro.armedSlot() >= 0 ? utf("Cancelar gravação") : utf("Gravar no acorde selecionado (toque o acorde no teclado)"));
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(keyboardButton).withParentComponent(this), [safe](int result) {
        if (safe == nullptr || safe->menuClosedBySpace()) return;
        if (result < 1) return;
        if (result == 4) { safe->pro.armCapture(safe->pro.armedSlot() >= 0 ? -1 : safe->selected); safe->refresh(); return; }
        safe->setParam("keyMode", result - 1);
        safe->updateHeader();
    });
}

void ChordCodeProEditor::showLinkMenu() {
    juce::PopupMenu menu;
    menu.setLookAndFeel(&laf);
    const int current = param("link");
    menu.addSectionHeader(utf("LINK COM O MELODY CODE"));
    menu.addItem(1, "Desligado", true, current == 0);
    for (int c = 1; c <= AudioMakersLink::channelCount; ++c)
        menu.addItem(c + 1, utf("Canal ") + juce::String(c), true, current == c);
    menu.addSeparator();
    menu.addItem(-1, utf("O Melody Code no mesmo canal recebe estes acordes"), false, false);
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(linkPill).withParentComponent(this), [safe](int result) {
        if (safe == nullptr || safe->menuClosedBySpace()) return;
        if (result < 1) return;
        safe->setParam("link", result - 1);
        safe->pro.publishLinkNow();
        safe->updateHeader();
    });
}

void ChordCodeProEditor::showBeatMenu() {
    juce::PopupMenu menu;
    menu.setLookAndFeel(&laf);
    const int current = param("beat");
    menu.addSectionHeader(utf("BATIDA DE REFERÊNCIA (TOCA NO PLAY)"));
    for (int i = 0; i < DrumMachine::patternCount; ++i) menu.addItem(i + 1, AMUI::displayCase(utf(DrumMachine::patternName(i))), true, current == i);
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(beatButton).withParentComponent(this), [safe](int result) {
        if (safe == nullptr || safe->menuClosedBySpace()) return;
        if (result < 1 || result > DrumMachine::patternCount) return;
        safe->setParam("beat", result - 1);
        safe->updateHeader();
    });
}

void ChordCodeProEditor::showHistory() {
    juce::PopupMenu menu;
    menu.setLookAndFeel(&laf);
    if (pro.historySize() == 0) menu.addItem(100, utf("Nenhuma geração anterior"), false);
    for (int i = 0; i < pro.historySize(); ++i) menu.addItem(i + 1, juce::String(i + 1) + ".  " + pro.historyLabel(i));
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(historyButton).withParentComponent(this), [safe](int result) {
        if (safe == nullptr || safe->menuClosedBySpace()) return;
        if (result <= 0 || result > 50) return;
        if (safe->pro.restoreHistory(result - 1)) safe->refresh();
    });
}

void ChordCodeProEditor::presentPanel(std::unique_ptr<juce::Component> panel, bool dismissable) {
    content.setEnabled(false);
    const float scale = panelScaleFor(*panel);
    overlay.present(*this, std::move(panel), dismissable, scale);
    overlay.grabKeyboardFocus();
}

void ChordCodeProEditor::showSettings() {
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    SettingsPanel::Model model;
    model.isSynced = [safe] { return safe != nullptr && *safe->pro.apvts.getRawParameterValue("bpmSync") > 0.5f; };
    model.manualBpm = [safe] { return safe != nullptr ? (int) *safe->pro.apvts.getRawParameterValue("manualBpm") : 120; };
    model.hostBpm = [safe] { return safe != nullptr ? juce::roundToInt(safe->pro.hostBpm()) : 120; };
    model.setSynced = [safe](bool value) { if (safe != nullptr) { safe->setParam("bpmSync", value ? 1 : 0); safe->updateHeader(); } };
    model.setManualBpm = [safe](int bpm) {
        if (safe == nullptr) return;
        safe->setParam("bpmSync", 0);
        if (auto* param = safe->pro.apvts.getParameter("manualBpm")) param->setValueNotifyingHost(param->convertTo0to1((float) bpm));
        safe->updateHeader();
    };
    model.licenseEmail = [safe] { return safe != nullptr ? safe->license->getEmail() : juce::String(); };
    model.updateAvailable = [safe] { return safe != nullptr && safe->updateAvailable; };
    model.checkForUpdates = [safe] { if (safe != nullptr) safe->checkForUpdates(); };
    model.changeLicense = [safe] { if (safe != nullptr) safe->showLicense(LicensePanel::Mode::change); };
    model.close = [safe] { if (safe != nullptr) safe->overlay.dismiss(); };
    model.windowScale = [safe] { return safe != nullptr ? safe->uiScale() / defaultWindowScale : 1.0f; };
    model.setWindowScale = [safe](float scale) {
        if (safe == nullptr) return;
        safe->license->setPreference(windowScaleKey, scale);
        safe->applyWindowScale(scale);
    };
    model.openManual = [safe] { if (safe != nullptr) safe->openManual(); };
    presentPanel(std::make_unique<SettingsPanel>(std::move(model)), true);
}

// The PDF guide ships inside the plugin; it is written next to the user's files and opened
// in the computer's PDF reader. TEMP is the fallback (a blocked or accented Documents folder).
void ChordCodeProEditor::openManual() {
    int size = 0;
    const char* data = BinaryData::getNamedResource("Chord_Code_Manual_pdf", size);
    if (data == nullptr || size <= 0) return;
    const juce::String name = "Chord Code " JucePlugin_VersionString " - Manual.pdf";
    for (auto folder : { juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("Audio Makers"),
                         juce::File::getSpecialLocation(juce::File::tempDirectory) }) {
        const auto file = folder.getChildFile(name);
        if (file.getSize() != (juce::int64) size) {
            folder.createDirectory();
            file.replaceWithData(data, (size_t) size);
        }
        if (file.getSize() == (juce::int64) size && file.startAsProcess()) return;
    }
}

void ChordCodeProEditor::checkForUpdates() {
    auto panel = std::make_unique<UpdatePanel>();
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    panel->onClose = [safe] { if (safe != nullptr) safe->overlay.dismiss(); };
    panel->onRetry = [safe] { if (safe != nullptr) safe->checkForUpdates(); };
    presentPanel(std::move(panel), true);
    if (updateChecker.isChecking()) return;
    updateChecker.start(JucePlugin_VersionString, [safe](UpdateChecker::Result result) mutable {
        if (safe != nullptr) safe->showUpdateResult(std::move(result));
    });
}

void ChordCodeProEditor::showUpdateResult(UpdateChecker::Result result) {
    if (result.succeeded) setUpdateAvailable(result.updateAvailable);
    auto* panel = dynamic_cast<UpdatePanel*>(overlay.getPanel());
    if (panel == nullptr) return;
    UpdatePanel::Info info { result.installedVersion, result.latestVersion, result.releaseNotes, result.error, result.downloadUrl };
    panel->setState(!result.succeeded ? UpdatePanel::State::failed
                    : result.updateAvailable ? UpdatePanel::State::available : UpdatePanel::State::upToDate, info);
}

void ChordCodeProEditor::checkLicense() {
    const auto licenseStatus = license->getStatus();
    if (licenseStatus == LicenseManager::Status::active) {
        if (dynamic_cast<LicensePanel*>(overlay.getPanel()) != nullptr) overlay.dismiss();
        license->revalidate(true);
        return;
    }
    if (auto* current = dynamic_cast<LicensePanel*>(overlay.getPanel()); current != nullptr && current->isLocked()) return;
    showLicense(licenseStatus == LicenseManager::Status::revoked ? LicensePanel::Mode::revoked : LicensePanel::Mode::activate);
}

void ChordCodeProEditor::showLicense(LicensePanel::Mode mode) {
    auto panel = std::make_unique<LicensePanel>(mode, license->getEmail());
    juce::Component::SafePointer<ChordCodeProEditor> safe(this);
    juce::Component::SafePointer<LicensePanel> safePanel(panel.get());
    panel->onSubmit = [safe, safePanel](juce::String email) {
        if (safe == nullptr) return;
        safe->license->activate(email, [safe, safePanel](LicenseManager::Outcome outcome) {
            const bool ok = outcome.kind == LicenseManager::Outcome::Kind::authorized;
            if (safePanel != nullptr) safePanel->finish(ok, outcome.message);
            if (ok && safe != nullptr && safe->overlay.getPanel() == safePanel.getComponent()) safe->overlay.dismiss();
        });
    };
    panel->onCancel = [safe] { if (safe != nullptr) safe->showSettings(); };
    presentPanel(std::move(panel), mode == LicensePanel::Mode::change);
}

void ChordCodeProEditor::changeListenerCallback(juce::ChangeBroadcaster*) {
    if (license->getStatus() != LicenseManager::Status::active) checkLicense();
}
