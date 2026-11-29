#include "PluginEditor.h"
using juce::Colour;

namespace {
struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets() {
    static const std::vector<Preset> p = {
        { "Codeine Dream", { { "tune_speed", 25 }, { "tune_scale", 2 }, { "eq_low", 3 }, { "eq_mid", -2 }, { "eq_air", -4 }, { "comp_amt", 60 }, { "drive_on", 1 }, { "drive_mix", 30 },
            { "double_mix", 55 }, { "chorus_on", 1 }, { "chorus_mix", 30 }, { "delay_mix", 30 }, { "delay_fb", 45 }, { "verb_mix", 35 }, { "verb_size", 70 },
            { "haze_on", 1 }, { "haze_mix", 40 }, { "haze_dark", 1800 } } },
        { "Hard Tune", { { "tune_speed", 0 }, { "tune_scale", 2 }, { "eq_air", 3 }, { "comp_amt", 55 }, { "delay_mix", 15 }, { "verb_mix", 18 } } },
        { "Dark Trap", { { "tune_speed", 12 }, { "tune_scale", 2 }, { "eq_low", 4 }, { "eq_mid", -3 }, { "eq_air", -6 }, { "comp_amt", 55 }, { "drive_on", 1 }, { "drive_drv", 14 },
            { "drive_mix", 35 }, { "double_mix", 35 }, { "delay_mix", 20 }, { "verb_mix", 18 } } },
        { "Wide Pluto", { { "tune_speed", 6 }, { "tune_scale", 4 }, { "eq_low", -1 }, { "eq_air", 6 }, { "double_mix", 70 }, { "double_w", 100 }, { "chorus_on", 1 }, { "chorus_mix", 45 },
            { "chorus_rate", 1.2f }, { "delay_mix", 22 }, { "verb_mix", 25 }, { "verb_size", 55 } } },
        { "Drowned Lean", { { "tune_speed", 35 }, { "tune_scale", 2 }, { "eq_low", 5 }, { "eq_mid", -4 }, { "eq_air", -9 }, { "comp_amt", 70 }, { "drive_on", 1 }, { "drive_drv", 10 },
            { "drive_mix", 40 }, { "double_mix", 60 }, { "chorus_on", 1 }, { "chorus_mix", 40 }, { "chorus_rate", 0.4f }, { "delay_mix", 38 }, { "delay_fb", 60 }, { "delay_bpm", 100 },
            { "verb_mix", 45 }, { "verb_size", 90 }, { "haze_on", 1 }, { "haze_mix", 60 }, { "haze_dark", 1200 } } } };
    return p;
}
juce::Font font(float h, bool boldItalic = true) { return juce::Font(juce::FontOptions(h, boldItalic ? (juce::Font::bold | juce::Font::italic) : juce::Font::plain)); }
}

// ------------------------------------------------------------------ look and feel
SyrupLNF::SyrupLNF() {
    setColour(juce::Slider::textBoxTextColourId, Colour(0xfff1e6ff)); setColour(juce::Slider::textBoxOutlineColourId, Colour(0x00000000));
    setColour(juce::Label::textColourId, Colour(0xffa98ad6));
    setColour(juce::ComboBox::backgroundColourId, Colour(0xff2a0f4f)); setColour(juce::ComboBox::textColourId, Colour(0xfff1e6ff));
    setColour(juce::ComboBox::outlineColourId, Colour(0xff5b2aa8)); setColour(juce::ComboBox::arrowColourId, Colour(0xffff5cd6));
    setColour(juce::PopupMenu::backgroundColourId, Colour(0xff1a0a30)); setColour(juce::PopupMenu::textColourId, Colour(0xfff1e6ff));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Colour(0xff7b2cff));
}
void SyrupLNF::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    auto b = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(5.f);
    const float r = std::min(b.getWidth(), b.getHeight()) / 2.f; const auto c = b.getCentre(); const float a = a0 + pos * (a1 - a0);
    g.setGradientFill(juce::ColourGradient(Colour(0xff6a2fc0), c.x - r * .3f, c.y - r * .4f, Colour(0xff1d0a3a), c.x + r * .5f, c.y + r * .6f, true));
    g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
    juce::Path track; track.addCentredArc(c.x, c.y, r, r, 0.f, a0, a1, true); g.setColour(Colour(0xff3a1a6e)); g.strokePath(track, juce::PathStrokeType(3.f));
    juce::Path val; val.addCentredArc(c.x, c.y, r, r, 0.f, a0, a, true); g.setColour(Colour(0xffff5cd6));
    g.strokePath(val, juce::PathStrokeType(3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    juce::Path ptr; ptr.addRoundedRectangle(-1.8f, -r + 5.f, 3.6f, r * .38f, 1.5f);
    g.fillPath(ptr, juce::AffineTransform::rotation(a).translated(c.x, c.y));
}
void SyrupLNF::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) {
    auto r = b.getLocalBounds().toFloat().reduced(4.f); const bool on = b.getToggleState();
    if (on) { g.setColour(Colour(0x66ff5cd6)); g.fillEllipse(r.expanded(3.f)); }
    g.setColour(on ? Colour(0xffff5cd6) : Colour(0xff12062a)); g.fillEllipse(r);
    g.setColour(on ? Colour(0xffff5cd6) : Colour(0xff5b2aa8)); g.drawEllipse(r, 2.f);
}

// ------------------------------------------------------------------ editor
SyrupEditor::SyrupEditor(SyrupProcessor& p) : juce::AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&lnf);
    for (auto& m : syrup::modules()) {
        auto c = std::make_unique<Card>(); c->name = m.name; c->onId = juce::String(m.id) + "_on";
        c->led.setClickingTogglesState(true); addAndMakeVisible(c->led);
        c->la = std::make_unique<BA>(proc.apvts, c->onId, c->led);
        for (auto& k : m.knobs) {
            auto kn = std::make_unique<Knob>();
            kn->s.setSliderStyle(juce::Slider::RotaryVerticalDrag); kn->s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 16);
            kn->s.setTextValueSuffix(k.unit);
            kn->l.setText(k.label, juce::dontSendNotification); kn->l.setJustificationType(juce::Justification::centred); kn->l.setFont(font(12.f, false));
            addAndMakeVisible(kn->s); addAndMakeVisible(kn->l);
            kn->a = std::make_unique<SA>(proc.apvts, juce::String(m.id) + "_" + k.key, kn->s);
            kn->s.setNumDecimalPlacesToDisplay(k.decimals);        // after the attachment, which resets the range
            kn->s.setDoubleClickReturnValue(true, k.def);
            c->knobs.push_back(std::move(kn));
        }
        cards.push_back(std::move(c));
    }
    keyBox.addItemList(syrup::keyNames(), 1); scaleBox.addItemList(syrup::scaleNames(), 1);
    addAndMakeVisible(keyBox); addAndMakeVisible(scaleBox);
    keyA = std::make_unique<CA>(proc.apvts, "tune_key", keyBox); scaleA = std::make_unique<CA>(proc.apvts, "tune_scale", scaleBox);
    presetBox.setTextWhenNothingSelected("Presets"); int id = 1; for (auto& pr : presets()) presetBox.addItem(pr.name, id++);
    presetBox.onChange = [this] { int i = presetBox.getSelectedId() - 1; if (i >= 0) applyPreset(i); };
    addAndMakeVisible(presetBox);
    juce::Random rnd; for (int i = 0; i < 55; ++i) bubbles.push_back({ rnd.nextFloat(), rnd.nextFloat(), 2.f + rnd.nextFloat() * 7.f, 0.0004f + rnd.nextFloat() * 0.0012f });
    setSize(980, 770);   // must come last: it triggers resized(), which needs the cards to exist
    startTimerHz(30);
}
SyrupEditor::~SyrupEditor() { stopTimer(); setLookAndFeel(nullptr); }

void SyrupEditor::applyPreset(int index) {
    for (auto* prm : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm)) { r->beginChangeGesture(); r->setValueNotifyingHost(r->getDefaultValue()); r->endChangeGesture(); }
    for (auto& kv : presets()[(size_t) index].v)
        if (auto* r = proc.apvts.getParameter(kv.first)) { r->beginChangeGesture(); r->setValueNotifyingHost(r->convertTo0to1(kv.second)); r->endChangeGesture(); }
}

void SyrupEditor::timerCallback() {
    t += 0.033f; lvl += (std::min(1.f, proc.outLevel.load() * 1.2f) - lvl) * 0.2f;
    for (auto& b : bubbles) { b.y -= b.s * (1.f + lvl * 4.f); if (b.y < -0.02f) { b.y = 1.02f; b.x = juce::Random::getSystemRandom().nextFloat(); } }
    repaint();
}

void SyrupEditor::resized() {
    if (cards.empty()) return;
    const int W = getWidth();
    presetBox.setBounds(W - 236, 34, 220, 28);
    auto place = [](Card& c, juce::Rectangle<int> area) {
        const int n = (int) c.knobs.size(); if (!n) return; const int cw = area.getWidth() / n;
        for (auto& k : c.knobs) { auto cell = area.removeFromLeft(cw); k->l.setBounds(cell.removeFromTop(16)); k->s.setBounds(cell); } };
    auto& tune = *cards[0]; tune.r = { 16, 100, W - 32, 120 };
    tune.led.setBounds(tune.r.getX() + 10, tune.r.getY() + 8, 26, 26);
    keyBox.setBounds(tune.r.getX() + 190, tune.r.getY() + 60, 90, 28); scaleBox.setBounds(tune.r.getX() + 296, tune.r.getY() + 60, 150, 28);
    place(tune, { tune.r.getRight() - 290, tune.r.getY() + 10, 280, 104 });
    const int gap = 12, cw = (W - 32 - 3 * gap) / 4, ch = 160;
    for (size_t i = 1; i < cards.size(); ++i) {
        auto& c = *cards[i]; const int col = (int) (i - 1) % 4, row = (int) (i - 1) / 4;
        c.r = { 16 + col * (cw + gap), 232 + row * (ch + gap), cw, ch };
        c.led.setBounds(c.r.getRight() - 34, c.r.getY() + 8, 26, 26);
        place(c, c.r.withTrimmedTop(40).reduced(6, 2));
    }
}

void SyrupEditor::paint(juce::Graphics& g) {
    const float w = (float) getWidth(), h = (float) getHeight();
    g.setGradientFill(juce::ColourGradient(Colour(0xff1c0640), 0, 0, Colour(0xff07010f), 0, h, false)); g.fillAll();
    g.setGradientFill(juce::ColourGradient(Colour::fromFloatRGBA(.55f, .16f, 1.f, .22f + lvl * .3f), w / 2, h * .7f, Colour::fromFloatRGBA(.55f, .16f, 1.f, 0.f), w / 2, h * 1.5f, true)); g.fillAll();
    for (auto& b : bubbles) {                                                       // rising bubbles
        const float bx = b.x * w + std::sin(t + b.r) * 8.f, by = b.y * h;
        g.setColour(Colour::fromFloatRGBA(.78f, .5f, 1.f, .2f)); g.fillEllipse(bx - b.r, by - b.r, 2 * b.r, 2 * b.r);
        g.setColour(Colour::fromFloatRGBA(1.f, .63f, 1.f, .3f)); g.drawEllipse(bx - b.r, by - b.r, 2 * b.r, 2 * b.r, 1.f); }
    for (int j = 0; j < 2; ++j) {                                                   // liquid level follows the audio
        juce::Path p; const float base = h * (.9f - lvl * .09f - (float) j * .02f); p.startNewSubPath(0, h);
        for (float x = 0; x <= w; x += 10.f) p.lineTo(x, base + std::sin(x * .012f * (j ? 1.7f : 1.f) + t * (j ? -.8f : 1.2f) + (float) j * 2.f) * 10.f + std::sin(x * .027f - t * .8f) * 5.f);
        p.lineTo(w, h); p.closeSubPath();
        g.setGradientFill(juce::ColourGradient(Colour::fromFloatRGBA(.75f, .31f, 1.f, j ? .4f : .55f), 0, base, Colour::fromFloatRGBA(.27f, .04f, .59f, .55f), 0, h, false)); g.fillPath(p); }
    g.setColour(Colour(0xff6a1bd6)); g.fillRect(0.f, 0.f, w, 18.f);                 // syrup dripping from the top
    for (int i = 0; i < 12; ++i) {
        const float x = w * ((float) i + .5f) / 12.f + std::sin((float) i * 7.f) * 18.f, len = 20.f + (36.f + std::sin((float) i * 3.1f) * 22.f) * (.5f + .5f * std::sin(t * .5f + (float) i * 1.7f));
        g.setGradientFill(juce::ColourGradient(Colour(0xff6a1bd6), 0, 0, Colour(0xffc25bff), 0, len, false));
        g.fillRoundedRectangle(x - 6.f, 0.f, 12.f, len - 4.f, 6.f); g.fillEllipse(x - 9.f, len - 13.f, 18.f, 18.f); }
    g.setGradientFill(juce::ColourGradient(Colour(0xffe9c9ff), 0, 20, Colour(0xff8a3cff), 0, 80, false)); g.setFont(font(54.f)); g.drawText("Syrup", 22, 22, 300, 64, juce::Justification::left);
    g.setColour(Colour(0xffa98ad6)); g.setFont(font(13.f, false)); g.drawText("vocal chain + pitch correction", 26, 82, 300, 16, juce::Justification::left);
    for (auto& cp : cards) {                                                         // module cards
        const bool on = proc.apvts.getRawParameterValue(cp->onId)->load() > .5f; const auto r = cp->r.toFloat();
        g.setColour(Colour(on ? 0xdd1a0a30 : 0xaa120624)); g.fillRoundedRectangle(r, 14.f);
        if (on) { g.setColour(Colour(0x337b2cff)); g.drawRoundedRectangle(r.expanded(2.f), 15.f, 3.f); }
        g.setColour(Colour(on ? 0xff7b2cff : 0xff3a1a6e)); g.drawRoundedRectangle(r, 14.f, 1.5f);
        g.setColour(Colour(on ? 0xfff1e6ff : 0xff8b73b0)); g.setFont(font(on && cp.get() == cards[0].get() ? 26.f : 19.f));
        g.drawText(cp->name, cp->r.getX() + (cp.get() == cards[0].get() ? 46 : 14), cp->r.getY() + 8, 150, 26, juce::Justification::left); }
    auto& tr = cards[0]->r; g.setColour(Colour(0xffa98ad6)); g.setFont(font(12.f, false));
    g.drawText("Key", tr.getX() + 190, tr.getY() + 42, 90, 16, juce::Justification::left); g.drawText("Scale", tr.getX() + 296, tr.getY() + 42, 150, 16, juce::Justification::left);
}
