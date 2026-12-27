#include "FxPage.h"
#include "ChordCodeTheme.h"
#include <cmath>

using namespace ChordCodeTheme;

namespace {
juce::String utf(const char* t) { return juce::String::fromUTF8(t); }
constexpr juce::uint32 panelFill = 0xff0f1217, panelLine = 0xff1c2029, visFill = 0xff0b0d12, visLine = 0xff191d25, gridLine = 0xff151920;

juce::String hz(double v) { return v >= 1000.0 ? juce::String(v / 1000.0, v >= 10000.0 ? 1 : 2).replaceCharacter('.', ',') + " kHz" : juce::String((int) std::lround(v)) + " Hz"; }
juce::String pct(double v) { return juce::String((int) std::lround(v * 100.0)) + "%"; }
juce::String db(double v) { return (v > 0.05 ? "+" : "") + juce::String(v, 1).replaceCharacter('.', ',') + " dB"; }
juce::String ms(double v) { return juce::String((int) std::lround(v)) + " ms"; }
juce::String level3(double v) { return v < 0.34 ? utf("Escuro") : v < 0.67 ? utf("Médio") : utf("Brilhante"); }

void panel(juce::Graphics& g, juce::Rectangle<float> r) {
    g.setColour(juce::Colour(panelFill));
    g.fillRoundedRectangle(r, 16.0f);
    g.setColour(juce::Colour(panelLine));
    g.drawRoundedRectangle(r.reduced(0.5f), 16.0f, 1.0f);
}
void overline(juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Colour c, float size = 11.0f, juce::Justification j = juce::Justification::centredLeft) {
    g.setColour(c);
    g.setFont(labelFont(size));
    g.drawText(text.toUpperCase(), r, j, false);
}

struct KnobSpec { const char* id; const char* title; int module; juce::String (*format)(double); const char* help; };
const KnobSpec knobSpecs[] {
    { "fxHighPass", "HIGH PASS", FxPage::filter, [](double v) { return hz(v); }, "HIGH PASS: corta o grave abaixo dessa frequência. Limpa o embolado e abre espaço pro baixo e pro kick." },
    { "fxLowPass", "LOW PASS", FxPage::filter, [](double v) { return hz(v); }, "LOW PASS: corta o agudo acima dessa frequência. Mais baixo = som abafado, lo-fi, distante." },
    { "fxResonance", "RESSONÂNCIA", FxPage::filter, [](double v) { return pct(v); }, "RESSONÂNCIA: realça a frequência de corte dos dois filtros. Pouco dá cor; muito dá aquele assobio de synth." },
    { "fxDrive", "DRIVE", FxPage::saturation, [](double v) { return pct(v); }, "DRIVE: quanto o som é empurrado na saturação. Pouco esquenta, muito distorce." },
    { "fxSatTone", "TOM", FxPage::saturation, [](double v) { return level3(v); }, "TOM: o brilho depois da saturação. Escuro tira o chiado, brilhante deixa mais presente." },
    { "fxSatMix", "MIX", FxPage::saturation, [](double v) { return pct(v); }, "MIX: quanto do som saturado entra junto do original (paralelo)." },
    { "fxThreshold", "THRESHOLD", FxPage::compressor, [](double v) { return db(v); }, "THRESHOLD: a partir de qual volume o compressor começa a segurar. Mais baixo = comprime mais." },
    { "fxRatio", "RATIO", FxPage::compressor, [](double v) { return juce::String(v, 1).replaceCharacter('.', ',') + ":1"; }, "RATIO: a força da compressão. 2:1 é suave, 4:1 cola bem, 8:1 já esmaga." },
    { "fxAttack", "ATTACK", FxPage::compressor, [](double v) { return ms(v); }, "ATTACK: quanto o compressor espera antes de segurar. Lento deixa o ataque das notas passar." },
    { "fxMakeup", "GANHO", FxPage::compressor, [](double v) { return db(v); }, "GANHO: devolve o volume que a compressão tirou." },
    { "fxWidth", "LARGURA", FxPage::stereo, [](double v) { return pct(v); }, "LARGURA: 0% é mono, 100% é o original, acima disso abre o estéreo pros lados." },
    { "fxChorus", "CHORUS", FxPage::stereo, [](double v) { return pct(v); }, "CHORUS: dobra o som com uma cópia que oscila. Engrossa e espalha pads e keys." },
    { "fxMonoBass", "GRAVE MONO", FxPage::stereo, [](double v) { return hz(v); }, "GRAVE MONO: abaixo dessa frequência o som fica no centro. Grave firme e sem fase no club." },
    { "fxFeedback", "FEEDBACK", FxPage::delay, [](double v) { return pct(v); }, "FEEDBACK: quantas repetições o eco faz. Alto = repete por muito tempo." },
    { "fxDelayTone", "TOM", FxPage::delay, [](double v) { return hz(v); }, "TOM: o agudo das repetições. Mais baixo deixa o eco escuro e atrás do som." },
    { "fxDelayMix", "MIX", FxPage::delay, [](double v) { return pct(v); }, "MIX: o volume do eco. De 10 a 25% já se sente sem sujar." },
    { "fxSize", "TAMANHO", FxPage::reverb, [](double v) { return pct(v); }, "TAMANHO: o tamanho da sala e o tempo da cauda." },
    { "fxPreDelay", "PRÉ-DELAY", FxPage::reverb, [](double v) { return ms(v); }, "PRÉ-DELAY: um respiro antes da sala entrar. Deixa o acorde nítido mesmo com bastante reverb." },
    { "fxBright", "BRILHO", FxPage::reverb, [](double v) { return level3(v); }, "BRILHO: o agudo da cauda. Escuro fica atrás, brilhante fica aberto." },
    { "fxReverbMix", "MIX", FxPage::reverb, [](double v) { return pct(v); }, "MIX: quanto da sala entra no som. Em pads e keys, de 20 a 35% já soa grande sem embolar." },
};
const char* const moduleNames[] { "FILTRO", "SATURAÇÃO", "COMPRESSOR", "ESTÉREO", "DELAY", "REVERB" };
const char* const powerIds[] { "fxFilterOn", "fxSatOn", "fxCompOn", "fxStereoOn", "fxDelayOn", "fxReverbOn" };
const char* const powerHelp[] {
    "FILTRO: liga o high pass e o low pass.", "SATURAÇÃO: liga a saturação (fita, válvula ou bit).", "COMPRESSOR: liga o compressor, que cola e segura o volume.",
    "ESTÉREO: liga largura, chorus e grave mono.", "DELAY: liga o eco no tempo da música.", "REVERB: liga a sala." };

void drawArcKnob(juce::Graphics& g, juce::Point<float> c, float radius, float proportion, bool hot) {
    const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
    const float a = a0 + (a1 - a0) * juce::jlimit(0.0f, 1.0f, proportion);
    juce::Path track; track.addCentredArc(c.x, c.y, radius, radius, 0.0f, a0, a1, true);
    g.setColour(juce::Colour(0xff20252f));
    g.strokePath(track, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path value; value.addCentredArc(c.x, c.y, radius, radius, 0.0f, a0, juce::jmax(a0 + 0.01f, a), true);
    juce::DropShadow(juce::Colour(orange).withAlpha(hot ? 0.75f : 0.5f), 8, {}).drawForPath(g, value);
    g.setGradientFill(accentGradient({ c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f }));
    g.strokePath(value, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const float body = radius - 8.0f;
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2a303c), c.x - body * 0.3f, c.y - body * 0.6f, juce::Colour(0xff14171e), c.x + body * 0.4f, c.y + body, true));
    g.fillEllipse(c.x - body, c.y - body, body * 2.0f, body * 2.0f);
    g.setColour(juce::Colour(hot ? 0xff3a4150 : 0xff2e3440));
    g.drawEllipse(c.x - body, c.y - body, body * 2.0f, body * 2.0f, 1.0f);
    const float ang = a - juce::MathConstants<float>::halfPi;
    juce::Line<float> needle(c, c.translated(std::cos(ang) * (body - 4.0f), std::sin(ang) * (body - 4.0f)));
    g.setColour(juce::Colours::white);
    g.drawLine(needle.withShortenedStart(body * 0.15f), 2.5f);
}
}

namespace ccui {
FxKnob::FxKnob() {
    setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    setMouseDragSensitivity(220);
    setVelocityBasedMode(false);
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void FxKnob::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    const bool hot = isMouseOverOrDragging() && isEnabled();
    const float radius = juce::jmin(28.0f, r.getWidth() * 0.5f - 4.0f);
    const juce::Point<float> c { r.getCentreX(), 6.0f + radius };
    drawArcKnob(g, c, radius, (float) valueToProportionOfLength(getValue()), hot);
    g.setColour(juce::Colour(isEnabled() ? orangeLight : textQuiet));
    g.setFont(semi(13.5f));
    g.drawText(format ? format(getValue()) : juce::String(getValue(), 1), juce::Rectangle<float>(0.0f, c.y + radius + 8.0f, r.getWidth(), 18.0f), juce::Justification::centred, false);
    overline(g, title, { 0.0f, c.y + radius + 27.0f, r.getWidth(), 14.0f }, juce::Colour(textSecondary).withAlpha(isEnabled() ? 1.0f : 0.5f), 10.5f, juce::Justification::centred);
}

MasterKnob::MasterKnob() { compact = true; title = "MASTER"; format = [](double v) { return v <= -35.9 ? utf("-∞") : db(v); }; }

void MasterKnob::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    const float radius = juce::jmin(22.0f, r.getHeight() * 0.5f - 2.0f);
    const juce::Point<float> c { 2.0f + radius, r.getCentreY() };
    drawArcKnob(g, c, radius, (float) valueToProportionOfLength(getValue()), isMouseOverOrDragging());
    const float tx = c.x + radius + 12.0f;
    overline(g, "MASTER", { tx, r.getCentreY() - 19.0f, 80.0f, 14.0f }, juce::Colour(textQuiet), 11.0f);
    g.setColour(juce::Colour(textPrimary));
    g.setFont(semi(17.0f));
    g.drawText(format(getValue()), juce::Rectangle<float>(tx, r.getCentreY() - 3.0f, 80.0f, 22.0f), juce::Justification::centredLeft, false);
    // meter
    for (int ch = 0; ch < 2; ++ch) {
        const auto bar = juce::Rectangle<float>(r.getRight() - 18.0f + 9.0f * (float) ch, r.getCentreY() - 20.0f, 6.0f, 40.0f);
        g.setColour(juce::Colour(0xff181c24));
        g.fillRoundedRectangle(bar, 3.0f);
        const float peak = level ? level(ch) : 0.0f;
        const float dbv = juce::Decibels::gainToDecibels(peak, -60.0f);
        const float h = juce::jlimit(0.0f, 1.0f, (dbv + 48.0f) / 48.0f) * bar.getHeight();
        if (h > 0.5f) {
            auto fill = bar.withTrimmedTop(bar.getHeight() - h);
            g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3ddc84), 0.0f, bar.getBottom(), juce::Colour(0xffff5a0a), 0.0f, bar.getY(), false));
            g.fillRoundedRectangle(fill, 3.0f);
        }
    }
}

void PowerSwitch::paintButton(juce::Graphics& g, bool over, bool) {
    const auto r = getLocalBounds().toFloat().withSizeKeepingCentre(32.0f, 18.0f);
    const bool on = getToggleState();
    if (on) {
        juce::Path p; p.addRoundedRectangle(r, 9.0f);
        juce::DropShadow(juce::Colour(orange).withAlpha(0.5f), 10, {}).drawForPath(g, p);
        g.setGradientFill(accentGradient(r));
    } else g.setColour(juce::Colour(over ? 0xff2e3440 : 0xff262b36));
    g.fillRoundedRectangle(r, 9.0f);
    const auto knob = juce::Rectangle<float>(14.0f, 14.0f).withCentre({ on ? r.getRight() - 9.0f : r.getX() + 9.0f, r.getCentreY() });
    g.setColour(on ? juce::Colours::white : juce::Colour(textQuiet));
    g.fillEllipse(knob);
}

void Choice::paint(juce::Graphics& g) {
    const auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff0b0d12));
    g.fillRoundedRectangle(r, 8.0f);
    g.setColour(juce::Colour(0xff1f242e));
    g.drawRoundedRectangle(r.reduced(0.5f), 8.0f, 1.0f);
    if (items.isEmpty()) return;
    const float w = (r.getWidth() - 4.0f) / (float) items.size();
    for (int i = 0; i < items.size(); ++i) {
        const auto cell = juce::Rectangle<float>(2.0f + w * (float) i, 2.0f, w, r.getHeight() - 4.0f);
        if (i == selected) { g.setColour(juce::Colour(0xff20252f)); g.fillRoundedRectangle(cell, 6.0f); }
        g.setColour(i == selected ? juce::Colour(textPrimary) : juce::Colour(0xff7d8594));
        g.setFont(labelFont(10.5f));
        g.drawText(items[i], cell, juce::Justification::centred, false);
    }
}

void Choice::mouseUp(const juce::MouseEvent& e) {
    if (items.isEmpty() || !getLocalBounds().contains(e.getPosition())) return;
    const int i = juce::jlimit(0, items.size() - 1, (int) ((e.position.x - 2.0f) / ((getWidth() - 4.0f) / (float) items.size())));
    if (onSelect) onSelect(i);
}
}

// ---- page --------------------------------------------------------------------------------------

FxPage::FxPage(ChordCodeProProcessor& p) : pro(p) {
    setOpaque(true);
    for (const auto& spec : knobSpecs) {
        Knob k;
        k.knob = std::make_unique<ccui::FxKnob>();
        k.knob->title = utf(spec.title);
        k.knob->format = spec.format;
        k.knob->setTooltip(utf(spec.help));
        k.module = spec.module;
        addAndMakeVisible(*k.knob);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(pro.apvts, spec.id, *k.knob);
        if (auto* parameter = pro.apvts.getParameter(spec.id))
            k.knob->setDoubleClickReturnValue(true, parameter->convertFrom0to1(parameter->getDefaultValue()));
        knobs.push_back(std::move(k));
    }
    for (int m = 0; m < moduleCount; ++m) {
        power[(size_t) m].setTooltip(utf(powerHelp[m]));
        power[(size_t) m].setMouseCursor(juce::MouseCursor::PointingHandCursor);
        addAndMakeVisible(power[(size_t) m]);
        powerAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(pro.apvts, powerIds[m], power[(size_t) m]));
    }
    satType.items = { "FITA", utf("VÁLVULA"), "BIT" };
    satType.setTooltip(utf("Tipo de saturação: FITA é redonda e quente, VÁLVULA é mais suja nos médios, BIT reduz a resolução (lo-fi digital)."));
    satType.onSelect = [this](int i) { setParam("fxSatType", (float) i); };
    delayTime.items = { "1/4", "1/8.", "1/8", "1/16" };
    delayTime.setTooltip(utf("Tempo do eco, preso no BPM: 1/4 (semínima), 1/8. (colcheia pontuada, o clássico), 1/8 e 1/16."));
    delayTime.onSelect = [this](int i) { setParam("fxDelayTime", (float) i); };
    pingPong.items = { "PING-PONG" };
    pingPong.setTooltip(utf("PING-PONG: as repetições pulam de um lado pro outro."));
    pingPong.onSelect = [this](int) { setParam("fxPingPong", pro.fxSettings().pingPong > 0.5f ? 0.0f : 1.0f); };
    reverbType.items = { "SALA", "HALL", "PLATE", utf("ESPAÇO") };
    reverbType.setTooltip(utf("Tipo de reverb: SALA curta, HALL grande e suave, PLATE brilhante (estúdio), ESPAÇO enorme e longo."));
    reverbType.onSelect = [this](int i) { setParam("fxReverbType", (float) i); };
    for (auto* c : { &satType, &delayTime, &pingPong, &reverbType }) { c->setMouseCursor(juce::MouseCursor::PointingHandCursor); addAndMakeVisible(*c); }
    syncChoices();
}

FxPage::~FxPage() { stopTimer(); }

void FxPage::visibilityChanged() { if (isVisible()) { syncChoices(); startTimerHz(30); } else stopTimer(); }

void FxPage::setParam(const char* id, float value) {
    if (auto* parameter = pro.apvts.getParameter(id)) parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    syncChoices();
    repaint();
}

void FxPage::syncChoices() {
    const auto s = pro.fxSettings();
    satType.selected = (int) s.satType; delayTime.selected = (int) s.delayTime; reverbType.selected = (int) s.reverbType;
    pingPong.selected = s.pingPong > 0.5f ? 0 : -1;
    for (auto* c : { &satType, &delayTime, &pingPong, &reverbType }) c->repaint();
    for (auto& k : knobs) k.knob->setEnabled(power[(size_t) k.module].getToggleState());
}

void FxPage::timerCallback() {
    const auto s = pro.fxSettings();
    const float gr = pro.fxGainReduction();
    const bool changed = std::memcmp(&s, &shown, sizeof(FxSettings)) != 0;
    if (changed) { shown = s; syncChoices(); repaint(); }
    else if (std::abs(gr - shownGr) > 0.05f && s.compOn > 0.5f) { shownGr = gr; repaint(moduleBounds(compressor)); }
    const double ph = pro.playPosition();
    if (ph != shownPlayhead) { shownPlayhead = ph; repaint(transportBounds()); }
}

juce::Rectangle<int> FxPage::moduleBounds(int m) const {
    const int w = (1552 - 32) / 3, h = 298;
    return { 24 + (m % 3) * (w + 16), 124 + (m / 3) * (h + 16), w, h };
}

juce::Rectangle<float> FxPage::visBounds(int m) const { return moduleBounds(m).toFloat().reduced(20.0f, 0.0f).withTrimmedTop(56.0f).withHeight(110.0f); }

juce::Rectangle<float> FxPage::presetChip(int i) const {
    float x = 420.0f;
    const auto& list = FxChain::presets();
    for (int k = 0; k < i; ++k) x += semi(13.5f).getStringWidthFloat(utf(list[(size_t) k].name)) + 30.0f + 8.0f;
    return { x, 16.0f + 28.0f, semi(13.5f).getStringWidthFloat(utf(list[(size_t) i].name)) + 30.0f, 36.0f };
}
juce::Rectangle<float> FxPage::arrow(int side) const { return { side < 0 ? 48.0f : 352.0f, 16.0f + 29.0f, 34.0f, 34.0f }; }
juce::Rectangle<float> FxPage::resetArea() const { return { 1576.0f - 24.0f - 104.0f, 16.0f + 27.0f, 104.0f, 38.0f }; }

void FxPage::resized() {
    for (int m = 0; m < moduleCount; ++m) {
        const auto b = moduleBounds(m);
        power[(size_t) m].setBounds(b.getX() + 16, b.getY() + 14, 40, 28);
        std::vector<ccui::FxKnob*> mine;
        for (auto& k : knobs) if (k.module == m) mine.push_back(k.knob.get());
        const int kw = (b.getWidth() - 20) / juce::jmax(1, (int) mine.size());
        for (size_t i = 0; i < mine.size(); ++i) mine[i]->setBounds(b.getX() + 10 + kw * (int) i, b.getY() + 180, kw, 106);
    }
    auto right = [this](int m, int w) { const auto b = moduleBounds(m); return juce::Rectangle<int>(b.getRight() - 20 - w, b.getY() + 15, w, 28); };
    satType.setBounds(right(saturation, 200));
    const auto d = right(delay, 250);
    delayTime.setBounds(d.withWidth(160)); pingPong.setBounds(d.withTrimmedLeft(168));
    reverbType.setBounds(right(reverb, 250));
}

void FxPage::mouseMove(const juce::MouseEvent& e) {
    int hit = -2;
    for (int i = 0; i < (int) FxChain::presets().size(); ++i) if (presetChip(i).contains(e.position)) hit = i;
    if (arrow(-1).contains(e.position)) hit = -10; if (arrow(1).contains(e.position)) hit = -11; if (resetArea().contains(e.position)) hit = -12;
    setMouseCursor(hit != -2 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    if (hit != hoveredChip) { hoveredChip = hit; repaint(0, 0, getWidth(), 120); }
    // help for the preset chips (read by the help strip of the editor)
    juce::String help;
    if (hit >= 0) help = utf(FxChain::presets()[(size_t) hit].name) + ": " + utf(FxChain::presets()[(size_t) hit].description);
    else if (hit == -10 || hit == -11) help = utf("Preset anterior / próximo.");
    else if (hit == -12) help = utf("ZERAR: desliga todos os efeitos (preset Limpo).");
    setTooltip(help);
}

void FxPage::mouseUp(const juce::MouseEvent& e) {
    const int count = (int) FxChain::presets().size();
    const int current = (int) *pro.apvts.getRawParameterValue("fxPreset");
    for (int i = 0; i < count; ++i) if (presetChip(i).contains(e.position)) { pro.applyFxPreset(i); syncChoices(); repaint(); return; }
    if (arrow(-1).contains(e.position)) { pro.applyFxPreset((current + count - 1) % count); syncChoices(); repaint(); }
    else if (arrow(1).contains(e.position)) { pro.applyFxPreset((current + 1) % count); syncChoices(); repaint(); }
    else if (resetArea().contains(e.position)) { pro.applyFxPreset(0); syncChoices(); repaint(); }
}

void FxPage::paint(juce::Graphics& g) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff15100b), (float) getWidth() * 0.5f, -180.0f, juce::Colour(background), (float) getWidth() * 0.5f, 360.0f, true));
    g.fillAll();
    const auto s = pro.fxSettings();
    const auto& list = FxChain::presets();
    const int current = juce::jlimit(0, (int) list.size() - 1, (int) *pro.apvts.getRawParameterValue("fxPreset"));

    // presets
    panel(g, { 24.0f, 16.0f, 1552.0f, 92.0f });
    for (int side : { -1, 1 }) {
        const auto a = arrow(side);
        g.setColour(juce::Colour(hoveredChip == (side < 0 ? -10 : -11) ? 0xff3a4150 : 0xff262b36));
        g.drawRoundedRectangle(a.reduced(0.5f), 9.0f, 1.0f);
        AMUI::drawIcon(g, side < 0 ? AMUI::Icon::left : AMUI::Icon::right, a.withSizeKeepingCentre(16.0f, 16.0f), juce::Colour(textSecondary));
    }
    overline(g, "PRESET DE FX", { 96.0f, 16.0f + 22.0f, 240.0f, 14.0f }, juce::Colour(textQuiet));
    g.setColour(juce::Colour(textPrimary));
    g.setFont(font(23.0f, true));
    g.drawText(utf(list[(size_t) current].name), juce::Rectangle<float>(96.0f, 16.0f + 38.0f, 250.0f, 30.0f), juce::Justification::centredLeft, false);
    for (int i = 0; i < (int) list.size(); ++i) {
        const auto c = presetChip(i);
        const bool on = i == current, hover = hoveredChip == i;
        if (on) {
            juce::Path p; p.addRoundedRectangle(c, c.getHeight() * 0.5f);
            juce::DropShadow(juce::Colour(orange).withAlpha(0.3f), 14, {}).drawForPath(g, p);
            g.setColour(juce::Colour(0xff24140a));
        } else g.setColour(juce::Colour(hover ? 0xff161a22 : 0xff11141a));
        g.fillRoundedRectangle(c, c.getHeight() * 0.5f);
        g.setColour(juce::Colour(on ? orangeBrand : (hover ? 0xff343a47 : 0xff232833)));
        g.drawRoundedRectangle(c.reduced(0.5f), c.getHeight() * 0.5f, 1.0f);
        g.setColour(on ? juce::Colours::white : juce::Colour(0xffaab2c0));
        g.setFont(semi(13.5f));
        g.drawText(utf(list[(size_t) i].name), c, juce::Justification::centred, false);
    }
    {
        const auto r = resetArea();
        g.setColour(juce::Colour(hoveredChip == -12 ? 0xff3a4150 : 0xff2a303c));
        g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);
        g.setColour(juce::Colour(0xffcfd5df));
        g.setFont(buttonFont(12.5f));
        g.drawText("ZERAR", r, juce::Justification::centred, false);
    }

    // modules
    const bool on[] { s.filterOn > 0.5f, s.satOn > 0.5f, s.compOn > 0.5f, s.stereoOn > 0.5f, s.delayOn > 0.5f, s.reverbOn > 0.5f };
    for (int m = 0; m < moduleCount; ++m) {
        const auto b = moduleBounds(m).toFloat();
        panel(g, b);
        g.setColour(juce::Colour(on[m] ? textPrimary : textSecondary));
        g.setFont(labelFont(13.5f));
        g.drawText(utf(moduleNames[m]), juce::Rectangle<float>(b.getX() + 64.0f, b.getY() + 14.0f, 200.0f, 28.0f), juce::Justification::centredLeft, false);
        juce::String sub;
        if (m == filter) sub = "HP " + hz(s.highPass) + "  ·  LP " + hz(s.lowPass);
        else if (m == compressor) sub = on[m] ? "GR " + db(pro.fxGainReduction()) : utf("desligado");
        else if (m == stereo) sub = utf("grave mono abaixo de ") + hz(s.monoBass);
        if (sub.isNotEmpty()) {
            g.setColour(juce::Colour(textQuiet));
            g.setFont(semi(12.0f));
            g.drawText(sub, juce::Rectangle<float>(b.getRight() - 300.0f, b.getY() + 14.0f, 280.0f, 28.0f), juce::Justification::centredRight, false);
        }
        const auto v = visBounds(m);
        g.setColour(juce::Colour(visFill));
        g.fillRoundedRectangle(v, 12.0f);
        g.setColour(juce::Colour(visLine));
        g.drawRoundedRectangle(v.reduced(0.5f), 12.0f, 1.0f);
        juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(v.reduced(1.0f).toNearestInt());
        if (!on[m]) g.setOpacity(0.35f);
        drawVisual(g, m, v, s);
    }

    // transport (buttons, loop bar and MASTER are the editor's, placed on top)
    const auto t = transportBounds().toFloat();
    panel(g, t);
    const double pos = pro.playPosition();
    const int bar = (int) (pos / 4.0) + 1, beat = (int) std::fmod(pos, 4.0) + 1, sixteenth = (int) (std::fmod(pos, 1.0) * 4.0) + 1;
    overline(g, utf("POSIÇÃO"), { t.getX() + 204.0f, t.getCentreY() - 22.0f, 100.0f, 14.0f }, juce::Colour(textQuiet));
    g.setColour(juce::Colour(textPrimary));
    g.setFont(semi(22.0f));
    g.drawText(juce::String(bar) + "." + juce::String(beat) + "." + juce::String(sixteenth), juce::Rectangle<float>(t.getX() + 204.0f, t.getCentreY() - 6.0f, 100.0f, 30.0f), juce::Justification::centredLeft, false);
}

void FxPage::drawVisual(juce::Graphics& g, int m, juce::Rectangle<float> v, const FxSettings& s) const {
    const auto accent = juce::Colour(orangeLight);
    g.setColour(juce::Colour(gridLine));
    for (int i = 1; i < 9; ++i) g.fillRect(v.getX() + v.getWidth() * (float) i / 9.0f, v.getY(), 1.0f, v.getHeight());
    juce::Path path;
    const float x0 = v.getX(), w = v.getWidth(), y0 = v.getY(), h = v.getHeight();
    if (m == filter) {
        auto xOf = [&](float f) { return x0 + w * (std::log10(f / 20.0f) / 3.0f); };   // 20 Hz .. 20 kHz
        const float q = 0.707f + s.resonance * 5.0f;
        for (int i = 0; i <= 200; ++i) {
            const float f = 20.0f * std::pow(1000.0f, (float) i / 200.0f);
            auto mag = [&](float fc, bool high) {
                const float r = high ? fc / f : f / fc;
                const float d = std::sqrt((1.0f - r * r) * (1.0f - r * r) + (r / q) * (r / q));
                return 1.0f / juce::jmax(1.0e-4f, d);
            };
            const float gain = mag(s.highPass, true) * mag(s.lowPass, false);
            const float dbv = juce::jlimit(-30.0f, 12.0f, juce::Decibels::gainToDecibels(gain));
            const float y = y0 + h * 0.42f - dbv / 30.0f * h * 0.5f;
            if (i == 0) path.startNewSubPath(x0 + w * (float) i / 200.0f, y); else path.lineTo(x0 + w * (float) i / 200.0f, y);
        }
        juce::Path fill(path); fill.lineTo(x0 + w, y0 + h); fill.lineTo(x0, y0 + h); fill.closeSubPath();
        g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.32f), 0, y0, accent.withAlpha(0.0f), 0, y0 + h, false));
        g.fillPath(fill);
        g.setColour(accent); g.strokePath(path, juce::PathStrokeType(2.5f));
        g.setColour(juce::Colours::white);
        for (float f : { s.highPass, s.lowPass }) {
            const float x = xOf(f);
            const float y = path.getPointAlongPath(0.0f).y;   // fallback
            float best = y, bestDx = 1.0e9f;
            for (float t = 0.0f; t <= 1.0f; t += 0.005f) { const auto pt = path.getPointAlongPath(path.getLength() * t); if (std::abs(pt.x - x) < bestDx) { bestDx = std::abs(pt.x - x); best = pt.y; } }
            g.fillEllipse(juce::Rectangle<float>(10.0f, 10.0f).withCentre({ x, best }));
        }
    } else if (m == saturation) {
        const float gn = 1.0f + s.drive * 14.0f;
        juce::Path wave;
        for (int i = 0; i <= 200; ++i) {
            const float t = (float) i / 200.0f;
            const float x = std::sin(t * juce::MathConstants<float>::twoPi * 2.0f) * 0.9f;
            float y = (int) s.satType == 2 ? std::round(x * (2.0f + (1.0f - s.drive) * 14.0f)) / (2.0f + (1.0f - s.drive) * 14.0f)
                                           : std::tanh(x * gn * 0.5f + ((int) s.satType == 1 ? 0.12f * x * x * gn : 0.0f)) / std::tanh(gn * 0.5f + 0.4f);
            y = y * s.satMix + x * (1.0f - s.satMix);
            const float px = x0 + w * t, py = y0 + h * 0.5f - y * h * 0.4f;
            if (i == 0) { wave.startNewSubPath(px, y0 + h * 0.5f - x * h * 0.4f); path.startNewSubPath(px, py); }
            else { wave.lineTo(px, y0 + h * 0.5f - x * h * 0.4f); path.lineTo(px, py); }
        }
        g.setColour(juce::Colour(0xff2a303c)); g.strokePath(wave, juce::PathStrokeType(1.5f));
        g.setColour(accent); g.strokePath(path, juce::PathStrokeType(2.5f));
    } else if (m == compressor) {
        const float thrY = y0 + h * (-s.threshold / 40.0f) * 0.85f + 6.0f;
        for (int i = 0; i < 56; ++i) {
            const float lvl = 0.3f + 0.6f * std::abs(std::sin((float) i * 0.7f) * 0.6f + std::sin((float) i * 0.23f) * 0.4f);
            const float top = y0 + h - lvl * h;
            const auto bar = juce::Rectangle<float>(x0 + 8.0f + (float) i * (w - 16.0f) / 56.0f, top, 4.0f, y0 + h - top);
            g.setColour(juce::Colour(0xff262b36)); g.fillRoundedRectangle(bar, 2.0f);
            if (top < thrY) { g.setColour(juce::Colour(orange)); g.fillRoundedRectangle(bar.withBottom(thrY), 2.0f); }
        }
        g.setColour(juce::Colour(updateYellow));
        const float dash[] { 4.0f, 4.0f };
        g.drawDashedLine({ x0, thrY, x0 + w, thrY }, dash, 2, 1.0f);
        g.setFont(semi(11.0f));
        g.drawText(db(s.threshold), juce::Rectangle<float>(x0 + w - 90.0f, thrY - 16.0f, 84.0f, 14.0f), juce::Justification::centredRight, false);
    } else if (m == stereo) {
        juce::Random r(7);
        const juce::Point<float> base { x0 + w * 0.5f, y0 + h - 8.0f };
        g.setColour(juce::Colour(0xff20252f));
        g.drawLine(base.x, base.y, base.x - h, y0 + 6.0f); g.drawLine(base.x, base.y, base.x + h, y0 + 6.0f);
        const float spread = juce::jlimit(0.05f, 1.6f, s.width * 0.8f + s.chorus * 0.3f);
        for (int i = 0; i < 360; ++i) {
            const float a = (r.nextFloat() - 0.5f) * spread * 1.4f, rad = std::pow(r.nextFloat(), 0.6f) * (h - 18.0f);
            g.setColour(accent.withAlpha(0.25f + 0.6f * r.nextFloat()));
            g.fillEllipse(base.x + std::sin(a) * rad * 1.9f - 1.2f, base.y - std::cos(a) * rad - 1.2f, 2.4f, 2.4f);
        }
        g.setColour(juce::Colour(textQuiet)); g.setFont(semi(11.0f));
        g.drawText("L", juce::Rectangle<float>(x0 + 10.0f, y0 + h - 22.0f, 20.0f, 14.0f), juce::Justification::centredLeft, false);
        g.drawText("R", juce::Rectangle<float>(x0 + w - 30.0f, y0 + h - 22.0f, 20.0f, 14.0f), juce::Justification::centredRight, false);
    } else if (m == delay) {
        static constexpr float beats[] { 1.0f, 0.75f, 0.5f, 0.25f };
        const float step = beats[juce::jlimit(0, 3, (int) s.delayTime)] * w / 4.5f;
        float level = 1.0f;
        for (int i = 0; i < 12 && x0 + 18.0f + step * (float) i < x0 + w - 10.0f; ++i) {
            const float bh = (h - 22.0f) * level;
            const bool right = s.pingPong > 0.5f && i % 2 == 1;
            g.setColour((right ? juce::Colour(amber) : juce::Colour(orange)).withAlpha(i == 0 ? 1.0f : 0.85f));
            g.fillRoundedRectangle(juce::Rectangle<float>(x0 + 18.0f + step * (float) i, y0 + h - 10.0f - bh, 11.0f, bh), 4.0f);
            level *= i == 0 ? s.delayMix * 2.5f + 0.15f : s.feedback;
            level = juce::jmin(level, 1.0f);
        }
    } else if (m == reverb) {
        const float decay = 1.5f + (1.0f - s.size) * 6.0f;
        const float pre = s.preDelayMs / 100.0f * 0.08f;
        juce::Path top, bottom;
        for (int i = 0; i <= 240; ++i) {
            const float t = (float) i / 240.0f;
            const float env = t < pre ? 0.0f : (t < pre + 0.04f ? (t - pre) / 0.04f : std::exp(-(t - pre - 0.04f) * decay));
            const float jitter = 0.7f + 0.3f * std::sin((float) i * 1.7f) * std::sin((float) i * 0.31f);
            const float a = env * jitter * (0.4f + s.reverbMix) * h * 0.42f;
            const float px = x0 + w * t;
            if (i == 0) { top.startNewSubPath(px, y0 + h * 0.5f - a); bottom.startNewSubPath(px, y0 + h * 0.5f + a); }
            else { top.lineTo(px, y0 + h * 0.5f - a); bottom.lineTo(px, y0 + h * 0.5f + a); }
        }
        juce::Path fill(top);
        for (int i = 240; i >= 0; --i) { const auto p = bottom.getPointAlongPath(bottom.getLength() * (float) i / 240.0f); fill.lineTo(p); }
        fill.closeSubPath();
        g.setGradientFill(juce::ColourGradient(accent.withAlpha(0.6f), x0, 0, accent.withAlpha(0.05f), x0 + w, 0, false));
        g.fillPath(fill);
        g.setColour(accent.withAlpha(0.9f)); g.strokePath(top, juce::PathStrokeType(1.4f));
    }
}
